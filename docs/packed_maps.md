# Maps packed with zstd

Settings > Gameplay > **PACK MAPS** (`game.pack_maps`) keeps the maps packed
with zstd on the storage, on Android, the Switch and the PS5. A slow card
reads a packed map faster than a plain one (the Switch's card measured
37 MB/s), and a packed map takes about half the room.

| Choice | What is packed |
| --- | --- |
| OFF | nothing more; maps packed already stay packed and load as before |
| WHEN LOADED | a map once the game has loaded it (a Custom Edition map's resource maps with it) |
| ALL MAPS | every map of `maps`, of `custom_maps` (and its folders, one level) and of `mcc_maps` (a package's folder and its own), then the maps that arrive: looked for when it is chosen, at each start and every 5 minutes (a file changed in the last 2 minutes, one being copied in, waits for the next look) |

## The format

A packed map is still `<name>.map`. Its bytes are Zstandard's seekable
format (`contrib/seekable_format` of zstd 1.5.7): independent frames of
1 MB of the map at level 19, then a skippable frame with the seek table and
each frame's XXH64 low 32 bits (`port/android/host/packed_map.c`). So:

- the map is read at any offset by unpacking only the frames there (on the
  bloodgulch benchmark, 1 MB frames cost 1% of the whole file's ratio:
  2.119 against 2.140);
- `zstd -d name.map -o plain.map` on a computer unpacks it whole.

What the frames hold is the map as the game reads it:

- Custom Edition, HaloMD, Halo PC and MCC maps and the resource maps
  (`bitmaps.map`, `sounds.map`, `loc.map`, by name and their type first):
  their bytes as they were, so a map's version in network games (the hash of
  its bytes) is unchanged;
- Xbox maps (zlib-packed after their header), the disc's and those of
  `custom_maps`: unpacked. The map copy takes an Xbox map whose size is its
  header's as it is (`source/cache/cache_files_decompress_windows.c`).

### An Xbox map's version

A `custom_maps` Xbox map's version in network games is the first 32 bits of
its zlib file's hash (map sharing's: BLAKE2b of `OpenCE map 1`, its size and
its 256 KB pieces' hashes). Unpacked, its bytes are other bytes, so the packer
works out both hashes as it packs and writes `<name>.map.version` beside it:

    map version 1
    <the unpacked map's hash, 64 hex digits> <its zlib file's version, 8>

`map_share_map_version` (`map_share_files.c`) takes that version while the
map is the bytes the file names (any other map of the name is its own hash's
version), so machines with the zlib file and those with the packed one play
together. The disc's maps have no version (0, never compared).

### MCC maps

The host reads MCC files itself, and reads a packed one's bytes as the game
does (`host_map_open`, `host_memory_files.c`): the fingerprints
(`host_mcc_hash.c`), and what file sharing sends (`host_file_share.c`).
The fingerprints are kept in `mcc_fingerprints.txt` by each file's path,
size and times; when the packer puts a packed file in an MCC file's place,
its part of each entry's key is made the packed file's
(`host_mcc_hash_file_replaced`), which reads as the same bytes, so nothing
is worked out again. A map's conversion takes the bytes the game read
(`host_mcc_convert.c`), unpacked already.

## Sharing

What is sent is always the map unpacked, as before: map sharing reads it
through the game's file calls, file sharing through `host_map_open`. A
`custom_maps` Xbox map is sent unpacked; its content hash is not its version,
so the host checks the offer against `map_share_file_version`, and a client
in a game on such a map (which only builds with
`custom_xbox_multiplayer_maps` join) takes the offer, then writes
`<name>.map.version` with the game's version, as the host keeps it. A second
version of a map is named for its version (`<name>_<version>.map`).

## Reading

The hosts answer the guest's file calls on the map cache already
(`port/android/host/host_memory_files.c`); a packed map is read there too.
A read-only open of a `.map` file whose first bytes are zstd's gives a
memory file's descriptor; reads unpack the frames they reach (the last 4
read kept, a frame about 6 ms on the Switch), stat and fstat give the map's
own size, writes are refused. Any other open is the system's. The Switch's
`host_syscall.c` sends its opens and stats there; Android's and the PS5's
reach it through `host_memory_file_guest_path_call`.

## Packing

`port/android/host/host_packed_maps.c`, one thread in each host at the
system's lowest priority (the Switch's helper core at priority 0x3F, the
PS5's lowest FIFO priority, Android's nice 19 and SCHED_IDLE), so it takes
only the time the game's threads leave. A map is packed into
`<name>.map.packed` beside it, every frame unpacked again and its checksum
checked, then put in the map's place with the map's times (not on the
Switch, whose file system keeps none) before the next map is packed. The
Switch cannot remove a file the game has open: a map being played is tried
again every 5 seconds until the game lets it go (or the setting is turned
off). On the Switch the map is removed and then the packed file renamed;
an open or stat of the map between the two waits for the rename
(`host_packed_maps_wait`, from `host_memory_files.c`). A `.packed` file
left by a run that stopped is removed, or put in place if its map is gone.

Each map packed is said to the player: "<name> correctly compressed", in a
game as the HUD's message, in the menus as the terminal's
(`host_packed_maps_message`, polled each frame by `packed_maps.c`). The guest tells the host the setting, the folders and the data root
(`host_packed_maps_configure`, `port/linux/game/packed_maps.c`) and each
map it loads (`host_packed_maps_loaded`, from `scenario_tags_load`), with a
Custom Edition map's or an MCC package's resource maps.

Level 19 packs about 1.3 MB/s on the Switch's core (bloodgulch, 44 MB, in
some 35 s); a large Custom Edition library takes hours, in the background.
Its memory is two frames and a Zstandard context of about 15 MB.

## Checks

`tools/test_packed_map.py` (the format: written, read at any offset, bad
files refused), `tools/test_host_syscall.py` (a packed map through the
guest's calls) and `tools/test_packed_maps.py` (the packer on folders of its
own: the disc's and `custom_maps`' Xbox maps unpacked, the latter's version
file against map sharing's hash worked out again, Custom Edition, resource
and MCC maps as they were, the MCC fingerprints moved, what is left alone,
WHEN LOADED) and `tools/test_host_mcc_hash.py` (the fingerprints' keys moved
to a packed file, and saved).
