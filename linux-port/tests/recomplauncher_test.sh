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
for v in DCP_LANGUAGE DCP_LOBBY_DIALECT DCP_BOT_COOK DCP_BOT_COOK_SPEED DCP_CONFIRM DCP_RUMBLE DCP_UPNP DCP_CHAT DCP_OWN_CAMERA; do
  eval "echo \"ENV $v=\${$v-unset}\""
done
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

# Settings from the game's page in RecompLauncher (recomplauncher.json `settings`, "in": "args"): ours have a value
# (--name=value, or --name value for a slider); the player's own launch options pass through to the game after them.
unset DCP_LOBBY DCP_NP_NAME
lobby_h="$(dirname "$script")/../tools/common/lobby_server.h"
shared=$(sed -n 's/.*kSharedUrl = "\([^"]*\)".*/\1/p' "$lobby_h")
has() { echo "$out" | grep -qx "$1"; }
out=$(DCP_RL_MAC_LANGUAGES="es-ES en" run --play "--game=$game")
check "no settings: the game gets only the copy" 'has "ARGS $game"'
check "the Mac's language by default" 'has "ENV DCP_LANGUAGE=es"'
out=$(DCP_RL_MAC_LANGUAGES="ca-ES fr-FR en" run --play "--game=$game")
check "the first Mac language the game has" 'has "ENV DCP_LANGUAGE=fr"'
out=$(DCP_RL_MAC_LANGUAGES="ja-JP pt-BR" run --play "--game=$game")
check "English when the Mac has none of them" 'has "ENV DCP_LANGUAGE=en"'
out=$(DCP_RL_MAC_LANGUAGES="es-ES" run --play "--game=$game" --language=de)
check "a chosen language wins" 'has "ENV DCP_LANGUAGE=de"'
out=$(DCP_RL_MAC_LANGUAGES="es-ES" run --play "--game=$game" --language=xx)
check "an unknown language is ignored" 'has "ENV DCP_LANGUAGE=es"'
out=$(run --play "--game=$game" --display=fullscreen --renderer=gpu --vsync=1 --window-size=1600x900)
check "display settings become the game's options" 'has "ARGS $game --fullscreen --renderer gpu --vsync --size 1600x900"'
out=$(run --play "--game=$game" --render-res=720p --fsr=1 --sharpening 40)
check "render resolution, FSR and sharpening" 'has "ARGS $game --scale 0.6667 --fsr --sharpen 1.20"'
out=$(run --play "--game=$game" --render-res=window)
check "render at the window's size" 'has "ARGS $game --scale window"'
out=$(run --play "--game=$game" --uhd=1 --render-res=1440p --fsr=1)
check "4K leaves out the render resolution and FSR, as the launcher does" 'has "ARGS $game --4k"'
out=$(run --play "--game=$game" --sharpening 0 --renderer=bad --render-res=bad --window-size=bad)
check "off and unknown values add nothing" 'has "ARGS $game"'
out=$(run --play "--game=$game" --uhd=1 --stats --vsync)
check "the player's own options come after the settings" 'has "ARGS $game --4k --stats --vsync"'
out=$(RECOMPLAUNCHER_MODE=bigpicture run --play "--game=$game" --uhd=1)
check "Big Picture stays full screen with settings" 'has "ARGS $game --fullscreen --4k"'
out=$(run --play "--game=$game")
check "game and controls defaults leave the game's own" 'has "ENV DCP_BOT_COOK=unset" && has "ENV DCP_BOT_COOK_SPEED=unset" && has "ENV DCP_CONFIRM=unset" && has "ENV DCP_RUMBLE=unset" && has "ENV DCP_UPNP=unset" && has "ENV DCP_CHAT=unset" && has "ENV DCP_OWN_CAMERA=unset"'
out=$(run --play "--game=$game" --ally-cooking=0 --ally-cook-speed 150 --rumble=0 --confirm=circle)
check "game and controls settings" 'has "ENV DCP_BOT_COOK=0" && has "ENV DCP_BOT_COOK_SPEED=150" && has "ENV DCP_RUMBLE=0" && has "ENV DCP_CONFIRM=circle"'
out=$(run --play "--game=$game" --ally-cook-speed 100)
check "the tuned cooking pace is the game's own" 'has "ENV DCP_BOT_COOK_SPEED=unset"'
out=$(run --play "--game=$game" --upnp=0 --chat=0 --own-camera=0)
check "online settings" 'has "ENV DCP_UPNP=0" && has "ENV DCP_CHAT=0" && has "ENV DCP_OWN_CAMERA=0"'
out=$(run --play "--game=$game" --server=shared)
check "the shared server, with its protocol and one camera" '[ -n "$shared" ] && has "LOBBY $shared" && has "ENV DCP_LOBBY_DIALECT=saulob" && has "ENV DCP_OWN_CAMERA=0"'
out=$(DCP_LOBBY=ws://10.0.0.2:1/ run --play "--game=$game" --server=shared)
check "the player's own lobby still wins" 'has "LOBBY ws://10.0.0.2:1/"'
out=$(run --prepare "--game=$game" --uhd=1 --language=fr)
check "the build takes no settings" 'has "ARGS $game"'

root="$(dirname "$script")/../.."
json="$root/recomplauncher.json"
check "recomplauncher.json names this repo" 'grep -q "\"repo\": \"Alountk/OpenCrown-MAC\"" "$json"'
check "recomplauncher.json starts this script" 'grep -q "opencrown-rl.sh" "$json"'
# Every argument the game's page can add is one this script takes (none reaches the game as it is).
page=$(python3 -I -c 'import json,sys
for s in json.load(open(sys.argv[1])).get("settings", []):
    for c in s.get("choices", []): print(" ".join(c.get("args", [])))
    if "slider" in s: print(" ".join(s["args"]).replace("{value}", str(s["slider"]["max"])))' "$json" | tr '\n' ' ')
check "recomplauncher.json has settings" '[ -n "$(echo $page)" ]'
out=$(eval "run --play \"--game=\$game\" $page")
check "every setting on the game's page is understood" '! echo "$out" | grep "^ARGS " | grep -q -- "--[a-z-]*=\|--sharpening\|--ally-cook-speed"'
check "recomplauncher.json names the logs folder the script writes" 'grep -q "\"logs\": \[{ \"path\": \"{data}/user/logs\" }\]" "$json"'

[ $fail -eq 0 ] && echo "recomplauncher: all tests passed"
exit $fail
