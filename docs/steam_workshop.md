# Steam Workshop

Settings > **STEAM WORKSHOP** signs in with Steam and downloads MCC content
into `mcc_maps`, on every build but the browser's (Steam refuses other sites'
pages). The Steam client is the game's own, `port/linux/src/steam_*.c`, and
the screen's model is `steam_downloads.c` (menu_functions.c's "port steam"
functions draw it). OpenCE runs a copy of it in its Android app's host; the
fixes it made there are taken back here (see "From OpenCE").

## What it does

- **Sign in** with the account name and password, typed in a text field on
  the screen's row with the system's keyboard. The password shows as stars, is
  RSA-encrypted under Steam's key for the account, and is never stored. Steam
  then asks for approval in the Steam app (which works with the app on the same
  phone) or for a Steam Guard code.

  The account must own Halo: The Master Chief Collection and Halo: Combat
  Evolved Anniversary, because Steam only gives the depots' keys to owners.
  An account that doesn't is told so, and BROWSE WORKSHOP stays shut.
- **MANAGE ACCOUNT:** the account, and **LOG OUT**, which revokes the sign-in
  with Steam (`Authentication.RevokeToken`) and then forgets it on the device.
  If Steam can't be reached, the sign-in is forgotten on the device only, and
  the screen says that Steam's own settings can deauthorize it.
- **MCC FILE STATUS:**
  - downloads the three shared resource maps from Halo: CE Anniversary's
    depot (976733) into `mcc_maps/_shared/singleplayer` and
    `mcc_maps/_shared/multiplayer`;
  - lists the downloads under way and queued, then the Workshop packages in
    `mcc_maps`, which it updates or removes. Each one's details end with its
    publisher.
- **BROWSE WORKSHOP:** the Halo 1 Workshop, 20 items at a time, by search,
  sort and type, with each item's preview picture and its publisher after
  its description.
- Installing an item builds it in `mcc_staging/steam_<id>`, then moves it into
  `mcc_maps/<id>/` whole, replacing an older copy. `steam/downloads.txt`
  records which version each item came from, which is how an update is told.
  Downloads wait in a queue of 32.

## Publishers

An item's publisher is the Steam name of the account that published it, who
may not be the original maker of what it holds ("Publisher" on the screens). Nothing
on the card names it, so the app's host asks Steam the first time an item is
shown in a run (`port/linux/src/workshop_authors.c`): the item's creator from
the public Web API (`ISteamRemoteStorage/GetPublishedFileDetails`, which needs
no key or sign-in), then the name on that account's profile
(`steamcommunity.com/profiles/<id>/?xml=1`). The lobby asks the same way for a
Workshop map, through the host (`host_steam_author`), and the desktop builds
ask from the game. Nothing is written to disk, and an item Steam could not
answer for is asked about again after 10 minutes at the soonest.

## Joining an MCC game

A joiner signed in with Steam installs a host's MCC package from Steam when
the package is a Workshop item (`port/linux/game/mcc_share.c`,
`steam_downloads.c`'s joiner's install), with no prompt, since the host is
not the only source. MCC's shared files come from Steam too when they're
missing; no host sends them. The host's offer is kept meanwhile, so the host
keeps counting the joiner as downloading, and the package is checked against
the host's fingerprint once it's in. If it doesn't match, or the install
fails, the joiner is asked to download it from the host as before.

Nothing new goes between the machines, so any host takes it, and a joiner
without a sign-in downloads from the host. The fingerprints the lobby and the
host's offer need are worked out in the app's host with the CPU's SHA-256 and
CRC32 instructions (`host_mcc_hash.c`) and kept on the card
(`mcc_fingerprints.txt`); an item is fingerprinted as it is installed.

## How it reaches Steam

- **Connection:** a secure WebSocket (`wss://<server>/cmsocket/`) to one of
  Steam's connection servers, found through `ISteamDirectory`
  (`cmtype=websockets`), or one of those the build knows when the directory
  can't be read. TLS is `posix_tls.c`'s, with Mbed TLS and the authorities in
  `tls_roots.h`, the same on every build. Steam's older TCP transport still
  accepts connections, and QR sign-in works on it, but since 2026-12-15 it
  answers every logon with result 20 (ServiceUnavailable), so don't go back to
  it: result 20 from every server means the transport, not a busy Steam.
- **Downloads:** a depot's manifest comes over HTTPS alone, since the chunks
  are checked against its hashes. Chunks come from the content servers over
  plain HTTP on kept-alive connections, as Steam's own client fetches them.
  - Each chunk is encrypted with the depot key and checked against its SHA-1
    after unpacking (LZMA, Zstandard or zip: `steam_unpack.c`).
  - A server that refuses a download (401, 403) is passed over after 500 ms
    and left out for five minutes.
  - A manifest with a malformed record, a chunk outside its file or
    overlapping another, an oversized chunk or file, or too many files is
    refused whole, rather than installing part of a package.
  - The download's speed shows beside its progress.

## The sign-in on the device

A refresh token is as good as the account to whoever holds it until it's
revoked, so the session file (`steam_seal.h`) is kept in the app's private
storage, not the data folder, and sealed with an AES-GCM key in the Android
Keystore that never leaves it (`HaloActivity.steamSeal`).

- **A copied file opens nowhere else:** a copy of the file doesn't open on
  another phone. It also stops opening once the app is uninstalled or the
  player logs out, because the key is deleted.
- **Without a key:** if the Keystore can't seal the token, it isn't written
  at all. The sign-in lasts until the app closes, and the log says so.
- **How the file is written:** to a `.part` file with mode 0600 (where the file
  system has modes), then renamed over the old one.
- **The token stays in the host:**
  - The guest only gets rows, texts and preview pictures.
  - What the player types passes through the guest once, and the guest wipes its
    copy.
  - The host wipes the password, the Steam Guard code, the token, the channel's
    keys and the message buffers that held any of them before freeing them.

## Removing and moving files

A staged folder's removal and its move into `mcc_maps` touch only paths that
`posix_mcc_share_path_safe` takes: no link from `mcc_maps`, `mcc_staging` or
`steamapps` down. A link in the tree is neither followed nor removed. Where
the no-replace rename is refused (Android's shared storage), the files move
one at a time, under the same check.

## From OpenCE

OpenCE took this client into its Android app's host (its PRs #669 and #670).
These of its changes are here:

- the chunked-answer length bound, manifests over HTTPS and their bounds;
- refused content servers passed over;
- the token never stored unsealed on Android, the Keystore seal, revoking at
  log out, and the wipes;
- no link followed when removing or moving;
- the download speed;
- the joiner's install from the Workshop.

Not taken: running the client in the host, and its screen changes (no QR
sign-in, the Mbed TLS crypto, previews decoded by Android).

## Tests

`tools/test_steam_client.py` builds the client natively with `-Wall -Wextra
-Werror` and checks everything that works offline:

- the crypto against known answers;
- the session file, desktop's and Android's (a stand-in for the Keystore);
- the chunk packings, chunked answers and manifests' bounds;
- removing and moving past links;
- the paths an item's files may take.

The sign-in, the downloads and the revoke need Steam and an account that owns
MCC, so they're only tested on devices.

## On the desktop

The desktop game (Linux 64-bit, macOS and Windows 64-bit) builds the same client in,
under `HALO_STEAM_CLIENT` (`tools/steam_client_build.py`; not the dedicated
server, the web build or the 32-bit builds), and `port/linux/src/steam_screen.c`
calls `steam_downloads.c`'s `host_steam_*` directly: a pointer's whole value
(`steam_host_address`), not a 32-bit guest address.

- **The screen:** SETTINGS > SYSTEM > MCC > **STEAM ACCOUNT** (`port/linux/game/ae_screen_steam.c`,
  its state logic `ae_steam_rules.c`): the account name and password (stars, never
  saved or logged), Steam Guard (the app's approval, or a code), MCC FILE STATUS
  (the three shared files, with progress), the Workshop page (search, TYPE, SORT, items and
  their card) and LOG OUT. It reads the client's state whole each frame and gives it
  commands (`ae_steam_downloads.h`, written inside `steam_downloads.c`'s unit as
  `ae_steam_downloads_api.inc`), not through the rows' text model. A first start with no MCC
  found offers it once (`MCC FROM STEAM`, `game.steam_first_start_asked`).
- **Staging:** DEV MODE's `menu steam <state>` runs the screen on a made-up client state with
  no Steam traffic (`menu steam open` is the real one).
- The sign-in's seal keeps no key of its own: a random 32-byte key sits in the
  system's secret store (`port/linux/src/ae_steam_secret.c`): the macOS login
  Keychain, the Secret Service on Linux (libsecret, loaded with `dlopen` when
  first asked for: nothing links to it), a DPAPI-wrapped file in the steam
  folder on Windows. Where there is none, the token is not written and the
  sign-in lasts until the game closes.
- `host_mcc_hash.c` uses its portable SHA-256 and CRC-32
  (`HOST_MCC_HASH_PORTABLE`), not the ARM instructions.
- Workshop preview pictures (`preview_decode`) are not decoded on the desktop: the
  desktop has a PNG decoder (`mcc_preview_image.c`) but no JPEG one, and Steam's image server
  answers with JPEG, so the item's card shows a box of the picture's size.
