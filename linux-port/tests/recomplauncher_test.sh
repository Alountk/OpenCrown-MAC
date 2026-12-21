#!/bin/sh
# Tests of packaging/opencrown-rl.sh, the program RecompLauncher runs (recomplauncher.json). play-mac.sh is replaced by a
# fake that prints what it was given. Usage: recomplauncher_test.sh <opencrown-rl.sh>
script="$1"
fail=0
check() { if ! eval "$2"; then echo "FAIL: $1"; fail=1; fi; }

tmp=$(cd "$(mktemp -d "${TMPDIR:-/tmp}/dcp_rl_XXXXXX")" && pwd)
trap 'rm -rf "$tmp"' EXIT
game="$tmp/my game"
mkdir -p "$game" && : > "$game/eboot.bin"
data="$tmp/install dir/recompdata"
fake="$tmp/play-mac.sh"
cat > "$fake" <<'EOF'
#!/bin/sh
echo "ARGS $*"
echo "WORK $DCP_WORK_DIR"
echo "GAME $DCP_GAME_DIR"
echo "SAVE $DCP_SAVE_ROOT"
echo "USER $DCP_USER_DIR"
echo "ONLY ${DCP_PLAY_BUILD_ONLY:-0}"
echo "LOBBY ${DCP_LOBBY:-unset}"
echo "NAME ${DCP_NP_NAME:-unset}"
[ -z "$FAKE_NINJA" ] || { echo "play-mac: unpacking 50%"; echo "[1/1] Linking CXX executable dcp_recompile"; echo "play-mac: recompiling your dump"; echo "[1/4] Building CXX object a.o"; echo "[4/4] Linking CXX executable dcp_run"; }
[ -z "$FAKE_CACHED" ] || { echo "play-mac: generated code is up to date"; echo "[0/2] Re-checking globbed directories..."; echo "ninja: no work to do."; }
[ -z "$FAKE_FAIL" ] || { echo "play-mac: cmake not found (brew install cmake)" >&2; exit 3; }
[ -z "$FAKE_CRASH" ] || kill -SEGV $$
[ -z "$FAKE_PIDFILE" ] || { echo $$ > "$FAKE_PIDFILE"; exec sleep 30; }
exit 0
EOF
run() { RECOMPLAUNCHER_DATA="$data" DCP_RL_PLAYMAC="$fake" sh "$script" "$@" 2>&1; }

out=$(run --prepare "--game=$game"); rc=$?
check "prepare succeeds" '[ $rc -eq 0 ]'
check "prepare only builds" 'echo "$out" | grep -qx "ONLY 1"'
check "prepare passes the game" 'echo "$out" | grep -qx "ARGS $game"'
check "the build goes to the data cache" 'echo "$out" | grep -qx "WORK $data/cache/build"'
check "a package is unpacked into the data cache" 'echo "$out" | grep -qx "GAME $data/cache/game"'
check "prepare ends at progress 1" 'echo "$out" | grep "^progress " | tail -1 | grep -q "^progress 1 "'

out=$(FAKE_NINJA=1 run --prepare "--game=$game")
check "unpacking moves the bar" 'echo "$out" | grep -q "^progress 0.20 Unpacking"'
check "building the tools does not jump the bar" '! echo "$out" | sed -n "1,/Recompiling your copy/p" | grep -q "Building the game"'
check "compiling moves the bar" 'echo "$out" | grep -q "^progress 0.66 Building" && echo "$out" | grep -q "^progress 0.99 Building"'

out=$(FAKE_CACHED=1 run --prepare "--game=$game")
check "a finished build says so" 'echo "$out" | grep -qx "progress 1 Already built"'

out=$(FAKE_FAIL=1 run --prepare "--game=$game"); rc=$?
check "a failed build keeps its exit code" '[ $rc -eq 3 ]'
check "the reason is printed last" 'echo "$out" | tail -1 | grep -q "cmake not found"'

out=$(run --prepare "--game=$tmp"); rc=$?
check "a folder without eboot.bin is refused" '[ $rc -ne 0 ] && echo "$out" | grep -q "^wrong-input game "'
check "nothing is built from a wrong folder" '! echo "$out" | grep -q "^ARGS"'

out=$(run --play "--game=$game")
check "play starts the game" 'echo "$out" | grep -qx "ARGS $game" && echo "$out" | grep -qx "ONLY 0"'
check "saves stay in the data folder" 'echo "$out" | grep -qx "SAVE $data/saves"'
check "settings and online identity stay in the data folder" 'echo "$out" | grep -qx "USER $data/user"'

out=$(RECOMPLAUNCHER_MODE=bigpicture run --play "--game=$game")
check "Big Picture starts full screen" 'echo "$out" | grep -qx "ARGS $game --fullscreen"'

out=$(RECOMPLAUNCHER_DATA= DCP_RL_PLAYMAC="$fake" sh "$script" --play "--game=$game" 2>&1); rc=$?
check "without a data folder it refuses to play" '[ $rc -ne 0 ] && echo "$out" | grep -q "RECOMPLAUNCHER_DATA"'

out=$(run --play "--game=$game" --stats "--scale" 2)
check "the player's launch options reach the game" 'echo "$out" | grep -qx "ARGS $game --stats --scale 2"'
out=$(RECOMPLAUNCHER_MODE=bigpicture run --play "--game=$game" --stats)
check "launch options keep Big Picture full screen" 'echo "$out" | grep -qx "ARGS $game --fullscreen --stats"'

# Logs: RecompLauncher sends the newest .log in folders.logs with a crash report.
logs="$data/user/logs"
rm -rf "$logs"
out=$(run --play "--game=$game")
check "play writes the game's output to a log" 'grep -qx "ARGS $game" "$logs/last_run.log"'
check "play still prints the game's output" 'echo "$out" | grep -qx "ARGS $game"'
out=$(FAKE_FAIL=1 run --play "--game=$game"); rc=$?
check "play keeps the game's exit code" '[ $rc -eq 3 ]'
check "errors go to the log too" 'grep -q "cmake not found" "$logs/last_run.log"'
out=$(FAKE_CRASH=1 run --play "--game=$game"); rc=$?
check "a crash keeps the shell's signal code" '[ $rc -eq 139 ]'
rm -rf "$logs"
for n in 1 2 3 4; do RUN=$n run --play "--game=$game" >/dev/null; echo "run $n" >> "$logs/last_run.log"; done
check "the newest run is last_run.log" 'grep -qx "run 4" "$logs/last_run.log"'
check "the two runs before it are kept" 'grep -qx "run 3" "$logs/last_run.1.log" && grep -qx "run 2" "$logs/last_run.2.log"'
check "older runs are dropped" '[ "$(ls "$logs" | wc -l | tr -d " ")" = 3 ]'
rm -rf "$logs"
(FAKE_FAIL=1 run --prepare "--game=$game" >/dev/null)  # a subshell: a variable set for a function call stays set
check "prepare writes its own log" 'grep -q "cmake not found" "$logs/prepare.log"'
chmod 555 "$logs"
out=$(FAKE_FAIL=1 run --play "--game=$game"); rc=$?
check "a log that cannot be written keeps the game's exit code" '[ $rc -eq 3 ] && echo "$out" | grep -q "cmake not found"'
out=$(FAKE_FAIL=1 run --prepare "--game=$game"); rc=$?
check "a log that cannot be written keeps the build's exit code" '[ $rc -eq 3 ]'
chmod 755 "$logs"
# Stop: RecompLauncher ends the program it started; the game must end with it.
pidfile="$tmp/game.pid"; rm -f "$pidfile"
RECOMPLAUNCHER_DATA="$data" DCP_RL_PLAYMAC="$fake" FAKE_PIDFILE="$pidfile" sh "$script" --play "--game=$game" >/dev/null 2>&1 &
wrapper=$!
n=0; while [ ! -s "$pidfile" ] && [ $n -lt 50 ]; do sleep 0.1; n=$((n + 1)); done
gamepid=$(cat "$pidfile" 2>/dev/null)
kill -TERM "$wrapper"; wait "$wrapper" 2>/dev/null
n=0; while [ -n "$gamepid" ] && kill -0 "$gamepid" 2>/dev/null && [ $n -lt 30 ]; do sleep 0.1; n=$((n + 1)); done
check "stopping the program stops the game" '[ -n "$gamepid" ] && ! kill -0 "$gamepid" 2>/dev/null'
[ -z "$gamepid" ] || kill -9 "$gamepid" 2>/dev/null

# A package is unpacked once into one folder: choosing another package must not keep the old one.
a="$tmp/a.pkg"; b="$tmp/b.pkg"; echo one > "$a"; echo another > "$b"
unpacked="$data/cache/game/eboot.bin"
run --prepare "--game=$a" >/dev/null
mkdir -p "$data/cache/game" && : > "$unpacked"
run --prepare "--game=$a" >/dev/null
check "the same package keeps its unpacked copy" '[ -f "$unpacked" ]'
run --prepare "--game=$b" >/dev/null
check "another package drops the old unpacked copy" '[ ! -e "$unpacked" ]'

mkdir -p "$data/cache/game" && : > "$unpacked"
DCP_PLAY_DRY=1 run --prepare "--game=$a" >/dev/null
check "a dry run leaves the unpacked copy alone" '[ -f "$unpacked" ]'

# Online: without these the game would use a lobby on this Mac, and show the macOS login name to other players.
unset DCP_LOBBY DCP_NP_NAME
default=$(sed -n 's/.*kOpenCrownUrl = "\([^"]*\)".*/\1/p' "$(dirname "$script")/../tools/common/lobby_server.h")  # the launcher's default (Settings::kDefaultLobby)
out=$(run --play "--game=$game")
check "online uses the launcher's public lobby" '[ -n "$default" ] && echo "$out" | grep -qx "LOBBY $default"'
name=$(echo "$out" | sed -n 's/^NAME //p')
check "online uses a random player name" 'echo "$name" | grep -Eqx "Player[0-9]{4}"'
check "the name is the same next time" 'run --play "--game=$game" | grep -qx "NAME $name"'
out=$(DCP_LOBBY=ws://10.0.0.2:1/ DCP_NP_NAME=Ana run --play "--game=$game")
check "the player's own lobby and name win" 'echo "$out" | grep -qx "LOBBY ws://10.0.0.2:1/" && echo "$out" | grep -qx "NAME Ana"'

root="$(dirname "$script")/../.."
json="$root/recomplauncher.json"
check "recomplauncher.json names this repo" 'grep -q "\"repo\": \"Alountk/OpenCrown-MAC\"" "$json"'
check "recomplauncher.json starts this script" 'grep -q "opencrown-rl.sh" "$json"'
check "recomplauncher.json names the logs folder the script writes" 'grep -q "\"logs\": \[{ \"path\": \"{data}/user/logs\" }\]" "$json"'

[ $fail -eq 0 ] && echo "recomplauncher: all tests passed"
exit $fail
