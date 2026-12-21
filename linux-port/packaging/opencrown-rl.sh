#!/bin/sh
# What RecompLauncher runs (see recomplauncher.json at the repository root). It ships at the top of the macOS zip, beside
# OpenCrown.app, and keeps everything the game writes inside $RECOMPLAUNCHER_DATA.
#   opencrown-rl.sh --prepare --game=<folder holding eboot.bin | game.pkg>   build from the player's copy, with progress lines
#   opencrown-rl.sh --play    --game=<the same>                              start the game
#   opencrown-rl.sh                                                          open the OpenCrown launcher (Easy Setup skipped)
set -eu

here=$(cd "$(dirname "$0")" && pwd)
die() { echo "opencrown: $*" >&2; exit 1; }

mode=""
game=""
# Our arguments come first; what follows them are the player's own launch options, for the game.
while [ $# -gt 0 ]; do
  case "$1" in
    --prepare) mode=prepare ;;
    --play) mode=play ;;
    --game=*) game=${1#--game=} ;;
    *) break ;;
  esac
  shift
done
[ -n "$mode" ] || exec open -W "$here/OpenCrown.app"

data=${RECOMPLAUNCHER_DATA:-}
[ -n "$data" ] || die "RECOMPLAUNCHER_DATA is not set: this script is started by RecompLauncher (otherwise open OpenCrown.app)"
case "$game" in
  *.pkg|*.PKG) [ -f "$game" ] || { echo "wrong-input game No package at $game"; exit 1; } ;;
  *) [ -f "$game/eboot.bin" ] || { echo "wrong-input game No eboot.bin in that folder. Pick your dumped CUSA10454 folder."; exit 1; } ;;
esac
playmac=${DCP_RL_PLAYMAC:-$here/OpenCrown.app/Contents/Resources/linux-port/play-mac.sh}

# cache/ folders are left out of backups and cloud saves: the build and the unpacked package can be made again.
export DCP_WORK_DIR="$data/cache/build"
export DCP_GAME_DIR="$data/cache/game"
export DCP_SAVE_ROOT="$data/saves"
export DCP_USER_DIR="$data/user"
logs="$DCP_USER_DIR/logs"  # folders.logs in recomplauncher.json: the newest .log there goes with a crash report
mkdir -p "$DCP_WORK_DIR" "$DCP_SAVE_ROOT" "$logs"

# <name>.log is the newest run; the two before it stay as <name>.1.log and <name>.2.log. Logs never stop the game: a
# folder that cannot be written only loses them.
keep_logs() {
  rm -f "$logs/$1.2.log" 2>/dev/null || true
  [ ! -f "$logs/$1.1.log" ] || mv "$logs/$1.1.log" "$logs/$1.2.log" 2>/dev/null || true
  [ ! -f "$logs/$1.log" ] || mv "$logs/$1.log" "$logs/$1.1.log" 2>/dev/null || true
}
status=$(mktemp "${TMPDIR:-/tmp}/dcp_rl_XXXXXX")
trap 'rm -f "$status" "$status.pipe"' EXIT

# Online, as the OpenCrown launcher sets it up: its public lobby and a random player name (else the game would look for a
# lobby on this Mac and show the macOS login name). DCP_LOBBY / DCP_NP_NAME in the launch options still win.
export DCP_LOBBY="${DCP_LOBBY:-wss://opencrown-lobby.networkhandler.workers.dev/}"
if [ -z "${DCP_NP_NAME:-}" ]; then
  [ -s "$DCP_USER_DIR/player_name" ] || awk -v seed="$(od -An -N2 -tu2 /dev/urandom)" 'BEGIN { print "Player" 1000 + seed % 9000 }' > "$DCP_USER_DIR/player_name"
  DCP_NP_NAME=$(cat "$DCP_USER_DIR/player_name")
fi
export DCP_NP_NAME

# play-mac.sh unpacks a package once. Remember which one, so choosing another package does not keep playing the old one.
case "$game" in
  *.pkg|*.PKG)
    from="$data/cache/game.from"
    id="$(stat -f '%z %m' "$game" 2>/dev/null || stat -c '%s %Y' "$game") $game"
    if [ "${DCP_PLAY_DRY:-0}" != 1 ] && [ "$(cat "$from" 2>/dev/null || true)" != "$id" ]; then
      rm -rf "$DCP_GAME_DIR"
      echo "$id" > "$from"
    fi ;;
esac

# The game's output goes to the launcher and to logs/last_run.log. The game runs as our child, its output through a pipe
# to tee, so that a Stop (SIGTERM to this script) reaches it and its exit code (128 + signal after a crash) is ours,
# whether or not the log could be written.
if [ "$mode" = play ]; then
  if [ "${RECOMPLAUNCHER_MODE:-}" = bigpicture ]; then set -- --fullscreen "$@"; fi
  keep_logs last_run
  mkfifo "$status.pipe"
  tee "$logs/last_run.log" < "$status.pipe" &
  tee_pid=$!
  # Set before the game starts, so that a Stop that comes early is not lost.
  game_pid="" stop=0
  trap 'stop=1; [ -z "$game_pid" ] || kill -TERM "$game_pid" 2>/dev/null || true' TERM INT HUP
  sh "$playmac" "$game" "$@" > "$status.pipe" 2>&1 &
  game_pid=$!  # play-mac.sh execs dcp_run: this is the game
  [ "$stop" = 0 ] || kill -TERM "$game_pid" 2>/dev/null || true
  rc=0; wait "$game_pid" || rc=$?
  # A Stop ends the wait early: wait again for the game's own exit code.
  while kill -0 "$game_pid" 2>/dev/null; do rc=0; wait "$game_pid" || rc=$?; done
  wait "$tee_pid" || true
  exit "$rc"
fi

# Turn play-mac's output into "progress <0..1> <text>" lines; everything else passes through, so a failure ends on its reason.
keep_logs prepare
{
echo "progress 0.01 Preparing"
{ rc=0; DCP_PLAY_BUILD_ONLY=1 sh "$playmac" "$game" 2>&1 || rc=$?; echo "$rc" > "$status"; } | awk '
  /^play-mac: unpacking [0-9]+%/ { p = $3 + 0; printf "progress %.2f Unpacking your package\n", p * 0.004; fflush(); next }
  /^play-mac: recompiling/ { game = 1; print "progress 0.42 Recompiling your copy"; fflush() }
  /^play-mac: generated code is up to date/ { game = 1; cached = 1 }
  game && /^\[[0-9]+\/[0-9]+\] (Building|Linking|Generating)/ { split(substr($1, 2, length($1) - 2), n, "/"); built = 1
    if (n[2] > 0) { v = 0.55 + 0.45 * n[1] / n[2]; if (v > 0.99) v = 0.99; printf "progress %.2f Building the game\n", v } }
  { print; fflush() }
  END { if (cached && !built) print "progress 1 Already built" }
'
} | tee "$logs/prepare.log" || true  # the build's result is in $status, whether or not the log could be written
rc=$(cat "$status")
[ "$rc" = 0 ] || exit "$rc"
echo "progress 1 Ready"
