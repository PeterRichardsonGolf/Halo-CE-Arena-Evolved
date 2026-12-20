#!/bin/bash
# soak: one long unattended bot game before a release, then one playback of its recording, as a few summary lines.
#
#   tools/ae_test/soak.sh <folder> [seconds]
#
# <folder> holds bin/halo (with brokers.txt and masters.txt beside it), data/ (the game's data root; the playback's
# list, test_runs/soak-replay.txt, is copied into data/test-runs/ when missing) and, for a build made on another machine, lib/ with that machine's
# loader (ld-linux-x86-64.so.2) and libraries. The game: AE CTF on Blood Gulch, one game as long as the run (score 50
# so it is not cut short), 8 legendary bots and a fighting player (debug.test_input bot), the replay recorder on,
# offscreen. Then the newest recording is played back through DEV MODE's TEST RUN. The summary (frame time and memory at
# the start, middle and end, crash words, stalls, recordings, playback) goes to <folder>/summary.txt. A run before is
# kept as <folder>/run-<time>/; nothing is deleted.
set -u
S=${1:?usage: soak.sh <folder> [seconds]}
SECONDS_RUN=${2:-3000}
S=$(cd "$S" && pwd) || exit 2
[ -x "$S/bin/halo" ] || { echo "no $S/bin/halo"; exit 2; }
# (the playback's list: this script's copy when the folder has none)
if [ ! -f "$S/data/test-runs/soak-replay.txt" ]; then
	mkdir -p "$S/data/test-runs"
	cp "$(dirname "$(readlink -f "$0")")/test_runs/soak-replay.txt" "$S/data/test-runs/" || exit 2
fi
cd "$S"
LD=()
if [ -f "$S/lib/ld-linux-x86-64.so.2" ]; then
	LD=("$S/lib/ld-linux-x86-64.so.2" --library-path "$S/lib:/lib/x86_64-linux-gnu:/usr/lib/x86_64-linux-gnu")
fi
run() {
	env SDL_VIDEODRIVER=offscreen SDL_AUDIO_DRIVER=dummy HALO_DATA_ROOT="$S/data" HALO_SAVE_ROOT="$S/save" \
		HALO_HIDDEN_WINDOW=1 HALO_UPDATE_AUTO=false HALO_NET_ONLINE=false HALO_NET_ADDRESS=127.0.0.31 HALO_ARENA_MENUS=1 \
		HALO_MCC_USE=never HALO_STATS_LOG=true "$@" nice -n 10 "${LD[@]}" "$S/bin/halo"
}
# (the run before, kept beside)
if [ -f "$S/out.log" ]; then
	keep="$S/run-$(date -r "$S/out.log" +%Y%m%d-%H%M%S)"
	mkdir -p "$keep"
	mv "$S/out.log" "$S/rss.log" "$S/replay.log" "$S/summary.txt" "$keep/" 2>/dev/null
	[ -d "$S/save/replays" ] && mv "$S/save/replays" "$keep/replays"
	[ -f "$S/data/debug.txt" ] && mv "$S/data/debug.txt" "$keep/debug.txt"
fi
mkdir -p "$S/save"
( while sleep 60; do p=$(pgrep -n -f "[b]in/halo$") && echo "$(date +%T) rss_kb $(awk '/VmRSS/{print $2}' /proc/$p/status)"; done ) \
	> "$S/rss.log" 2>&1 &
W=$!
START=$(date +%s)
MINUTES=$(( SECONDS_RUN / 60 - 3 ))
[ "$MINUTES" -ge 1 ] || MINUTES=1
run HALO_NETWORK_TEST=local:bloodgulch HALO_NETWORK_TEST_GAMETYPE="AE CTF" HALO_NETWORK_TEST_START=5 \
	HALO_EXIT_AFTER="$SECONDS_RUN" HALO_NETWORK_TEST_TIME_LIMIT="$MINUTES" HALO_NETWORK_TEST_SCORE=50 \
	HALO_BOTS=8 HALO_BOT_SKILL=legendary HALO_BOT_TEAMS=even HALO_BOT_EVENTS=1 HALO_TEST_INPUT=bot:7 \
	HALO_NET_RECORD_REPLAYS=true > "$S/out.log" 2>&1
rc=$?
kill $W 2>/dev/null
END=$(date +%s)
# (the playback: the next revision and `retest` it each run, or a passed test is not played again)
F="$S/data/test-runs/soak-replay.txt"
R=$(( $(awk '/^revision/{print $2; exit}' "$F") % 30000 + 1 ))
sed -i -e "s/^revision .*/revision $R/" -e '/^retest /d' -e "s/^test play$/test play\nretest $R/" "$F"
run HALO_DEV_MODE=1 HALO_TEST_RUN=soak-replay HALO_TEST_RUN_AUTO=PASS:25 HALO_EXIT_AFTER=180 > "$S/replay.log" 2>&1
python3 - "$S" "$rc" "$((END - START))" > "$S/summary.txt" <<'PY'
import re, statistics, sys
from pathlib import Path

S, rc, secs = Path(sys.argv[1]), sys.argv[2], int(sys.argv[3])
log = (S / "out.log").read_text(errors="replace")
play = log.split("ae postgame: open")[0]
fps = [float(m) for m in re.findall(r"STATS fps=([\d.]+)", play)]
third = max(1, len(fps) // 3)


def ms(part):
    return f"{1000 / statistics.median(part):.2f} ms (median of {len(part)} s)" if part else "none"


rss = [line.split() for line in (S / "rss.log").read_text().splitlines() if "rss_kb" in line]


def pick(index):
    return f"{rss[index][0]} {int(rss[index][2]) // 1024} MB" if rss else "none"


words = [line for line in log.splitlines()
         if re.search(r"segfault|sigsegv|assert|abort|crash", line, re.I) and "crash 0" not in line
         and "drive_crash" not in line]
stalls = [line for line in play.splitlines()
          if (m := re.search(r"STATS fps=([\d.]+)", line)) and float(m.group(1)) < 5]
recordings = sorted([*(S / "save").rglob("*.ocreplay"), *(S / "data" / "replays").glob("*.ocreplay")],
                    key=lambda p: p.stat().st_mtime)
recordings = [p for p in recordings if p.stat().st_mtime >= (S / "out.log").stat().st_mtime - secs - 60]
# (the playback's lines are in its stdout or, when the game writes its log to the data root, in data/debug.txt)
replay = (S / "replay.log").read_text(errors="replace")
debug = S / "data" / "debug.txt"
if debug.is_file():
    replay += "\n" + debug.read_text(errors="replace")
played = re.findall(r"replay: the game is loaded; playing from tick \d+", replay)
print(f"exit {rc}, ran {secs} s, log {len(log) // 1024} KB, {log.count(chr(10))} lines")
print(f"frame time start {ms(fps[:third])}, middle {ms(fps[third:2 * third])}, end {ms(fps[2 * third:])}")
print(f"memory start {pick(0)}, middle {pick(len(rss) // 2) if rss else 'none'}, end {pick(-1)} ({len(rss)} samples)")
print(f"crash words {len(words)}; seconds under 5 fps (stalls) {len(stalls)}")
print(f"seconds of play {len(fps)}; post-game screens {log.count('ae postgame: open')}; weapon cache: "
      + (re.findall(r"weapon cache: [^\n]{0,90}", log) or ["(no line)"])[-1])
print(f"recordings {len(recordings)} ({', '.join(p.name for p in recordings[-2:])}); playback: "
      + ("PLAYED: " + played[0] if played else
         "NOT PLAYED: " + "; ".join(re.findall(r"replay: [^\n]{0,100}", replay)[-2:])))
PY
cat "$S/summary.txt"
