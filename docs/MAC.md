# OpenCrown on macOS (Apple Silicon)

This repository is a fork of [Nezara/OpenCrown-PC](https://github.com/Nezara/OpenCrown-PC) that runs **Dragon's Crown Pro natively on Apple Silicon**. All credit for the project itself (the loader, the PS4 system libraries, the renderer, saves, online play) goes to the upstream author. This page covers only what the fork adds. The main [README](../README.md) is upstream's and is left as it is, so that upstream changes merge cleanly.

> [!IMPORTANT]
> **No game files are included, and none will ever be.** You need your own decrypted dump of Dragon's Crown Pro (CUSA10454): the folder with `eboot.bin` and `sce_module/libc.prx`.

## How it differs from upstream

Upstream runs the game's x86-64 code directly on the CPU. An Apple Silicon Mac cannot do that, so this fork **statically recompiles your own dump to C++** and builds it natively for arm64 (no JIT, no emulator). The recompiler (`linux-port/recomp/`) reads your `eboot.bin` and PRX modules and writes C++ into a folder outside this repository. Nothing derived from your game files is ever committed. The rest of the stack (HLE, renderer, audio, input, online) is upstream's, with Mac-specific fixes.

Progress and open items are tracked in [ROADMAP.md](ROADMAP.md).

## Requirements

- A Mac with Apple Silicon and macOS 14 (Sonoma) or later, with the Xcode command line tools (`xcode-select --install`)
- `cmake` (and `ninja`, used when installed)
- Your own dump, as described above

## Play

```sh
cd linux-port
./play-mac.sh /path/to/your/dump/CUSA10454          # the folder holding eboot.bin
./play-mac.sh /path/to/eboot.bin --fullscreen       # extra options go to dcp_run
./play-mac.sh /path/to/game.pkg                     # your own fake PKG: unpacked once, then reused
```

The first run recompiles your dump and builds the game (a few minutes); later runs take seconds, until the dump or the recompiler changes. Generated code lives in `~/Library/Application Support/OpenCrown/build` (override with `DCP_WORK_DIR`; the script refuses a folder inside a git repository). Saves, settings and logs are in `~/Library/Application Support/OpenCrown/`.

## Installing from the PKG

`play-mac.sh` also takes your fake `.pkg` (the one you would otherwise extract by hand). `dcp_pkg`, a small program built with the
tools, unpacks it once into `~/Library/Application Support/OpenCrown/game` (about 6 GB) and later runs reuse that folder. To keep it
on another disk set `DCP_GAME_DIR=/Volumes/Other/DragonsCrown`. The package is unpacked beside the destination under a `.partial` name
and renamed only when complete, so a cancelled run leaves no half install. Only fake packages work; packages encrypted for a console
are refused. `dcp_pkg info <file.pkg>` lists what is inside. Unpacked, the game files match a hand-made dump (checked: the eboot, the
modules and both CPK files are identical; a few `sce_sys` metadata files differ and nothing reads them).

In the launcher, the Game page has "Use a PKG instead..."; with a package chosen, an "Unpack the game into" field appears (empty = the default folder) and the first Play shows the unpacking as its first step with a percentage. The app ships `dcp_pkg` next to the launcher; from a source tree `play-mac.sh` builds it once (its crypto is Mbed TLS, built with it; no OpenSSL needed).

`dcp_pkg` is GPL-2.0-or-later code (from shadPS4) and runs as its own process; see `linux-port/tools/dcp_pkg/README.md` and `NOTICE.md`.

## The launcher on macOS

```sh
cd linux-port
cmake -S . -B build -DDCP_RECOMPILED=ON
cmake --build build --target opencrown_launcher
./build/opencrown-launcher
```

The launcher is upstream's, adapted for macOS:

- **Play** runs `play-mac.sh` and shows its step (1 preparing, 2 recompiling, 3 building) with a progress bar; the last files of step 3 are your game's own generated code and take the longest. **Stop** ends it.
- **Update** (bottom left of the sidebar) follows this fork's releases (`Alountk/OpenCrown-MAC`, tags `v<upstream>-mac.<n>`), not upstream's. At start it asks GitHub for the list (switch it off on that page); **Download and install** downloads `OpenCrown-<ver>-macos-arm64.zip`, checks its size and SHA-256 against the release, unpacks it next to the app, verifies the new app's code signature, swaps the whole app in one step and restarts the launcher. If the download, the checks or the replacement fail, the app you have is left as it was (if only the restart fails, the new app is already installed: start it by hand). It needs the app in a folder you can write to; it was tried from a copy outside `/Applications`, not from `/Applications` itself. Otherwise, or when the launcher is a build from source, the page says so and **Open release page** is the way. Your game files, saves, settings and the compiled game code live outside the app and are not touched, but a release that changes the game code recompiles it at the next Play (the changelog says so).
- **Settings > Renderer**: Auto picks SDL GPU on Metal (the default since this change; before it, `play-mac.sh` forced OpenGL; smoother than OpenGL in our measurements), OpenGL stays available if Metal gives you trouble (`--renderer gl` from a terminal does the same). FSR 1 upscaling and sharpening work on Metal.
- In the game, hold for 2 seconds **touchpad click + Options** on a PlayStation pad (**View + Menu** on an Xbox pad) to quit.

## As an app

```sh
cd linux-port
sh packaging/make-app-mac.sh          # writes linux-port/dist/OpenCrown.app and OpenCrown-<version>-mac.<n>.dmg
```

The app is the launcher plus a copy of the source tree. Play works as above: the first run recompiles your dump and builds the game on your Mac, so it needs `cmake` and the Xcode command line tools too. The `.dmg` holds the app and a link to Applications: open it and drag the app across. The app is signed ad hoc, not notarized (that needs a paid Apple Developer account, which this free project does not use): the first time, macOS blocks it: on macOS 14, right click it and choose **Open**; on macOS 15 and later, open System Settings > Privacy & Security and click **Open Anyway**. Its icon is `linux-port/packaging/AppIcon.png`, made from the project logo (with its own background) by `make-icon.py`. No game files are inside it.

With Homebrew: `brew install --cask alountk/tap/opencrown` ([the tap](https://github.com/Alountk/homebrew-tap)). It also installs `cmake`; the first open is blocked the same way. The launcher's Update page has not been tried from `/Applications`, where Homebrew puts the app (see above). `brew uninstall` leaves your game files, saves and settings.

## RecompLauncher

Each release also carries `OpenCrown-<version>-mac.<n>-macos-arm64.zip` for [RecompLauncher](https://recomplauncher.com): the app, `opencrown-rl.sh` and `recomplauncher.json`. The launcher asks for your CUSA10454 folder or PKG, the script builds the game from it and starts it, and everything the game writes stays in the launcher's data folder (`recompdata`): saves and settings, plus the build and the unpacked package under `cache`. The Xcode command line tools and `cmake` are still needed, and the first build downloads its dependencies; the game's page lists them under System Requirements.

The game's page in RecompLauncher has OpenCrown's settings, as in the launcher: language (your Mac's by default), display, window size, 4K rendering, render resolution, VSync, FSR, sharpening and renderer; allies that cook and their pace; vibration and the confirm button; server, separate cameras, room chat and UPnP. RecompLauncher adds them to the command line on Play and `opencrown-rl.sh` turns them into the game's options and environment, as the launcher does. The player name and a server of your own are not there (RecompLauncher has no text fields): the name stays a random one, the server OpenCrown's or the shared one. Launch options of your own still reach the game after the settings.

Logs go to `recompdata/user/logs`: `last_run.log` is the newest game (the two before it stay as `last_run.1.log` and `last_run.2.log`) and `prepare.log` the newest build. RecompLauncher sends the newest one with a crash report, and **Open Logs Folder** on the game's page opens the folder.

Checked by running the script by hand from an unzipped copy, with an unpacked game folder. Not checked: inside RecompLauncher itself, and with a PKG through it. The logs, the button and the requirements were checked with the script's tests and the schema, not in the app.

## Controllers

PlayStation and Xbox controllers work out of the box: the game reads them through SDL's gamepad API, which already maps them. The launcher's Controls page draws a PlayStation controller with a label on every button showing the key bound to it. Hover a label to colour its button; click it to rebind.

![The controller drawings of the Controls page: PlayStation and Xbox, front and top views](img/mac-controllers.png)

For any other controller, or if buttons do the wrong thing, use **Set up a gamepad...** on the Controls page. It asks for each button in turn, shows the drawing with the button it wants, and saves the mapping in your user folder (`gamepad_mappings.txt`), which the game loads at start.

On an Xbox pad the View button takes the place of the PlayStation touchpad click.

To swap buttons on one pad, use **Gamepad buttons...** on the Controls page: pick a connected gamepad (its drawing, Xbox's or PlayStation's, appears), click a button on it and press the button of that gamepad that should act as it. Each pad keeps its own layout, saved in `pad_buttons.ini` in your user folder (delete the file or use **Restore this gamepad's defaults** to undo). A pad is identified by its serial number when SDL reports one (two identical pads stay apart); otherwise by model and order of connection, so identical pads without a serial may swap layouts if you plug them in a different order. Which player each pad controls is still decided by the game. Sticks are not remapped. No recompile is needed.

## Checking the recompiler

`linux-port/tests/t7_compare.py` runs your dump twice with the same scripted input (a Cross press every 150 vblanks) and compares frames at fixed vblanks: the recompiled arm64 `dcp_run` against the x86-64 build running under Rosetta 2 (build it with `build.sh`; Rosetta only advertises AVX when `ROSETTA_ADVERTISE_AVX=1`, which the script sets). It needs python3 with Pillow and keeps the frames outside the repository. Result so far (M2 Pro, `--noise` shows how much the reference varies by itself):

- Up to the title (vblank 1200: the save prompt and the first screens) the arm64 frames are identical to the reference, within 1 of 255 on any channel.
- On the character creation screen they differ, but this is not shown to be a recompiler fault. The reference differs from itself only in the random default name. Against it, the arm64 build differs in about 0.9% of the pixels, steady from about vblank 1870: the on-screen keyboard keys are red on arm64 and grey in the reference after the Cross press at vblank 1850. Moving that press by a few vblanks gives three different states (dark, grey, red) in **both** builds, and the reference also shows the red state when nothing is pressed. So the game state there depends on timing, and the two builds run at different speeds. A fixed-vblank script is therefore only reliable up to the title; beyond it, a deterministic clock (game time advancing by vblank) or input driven by what is on screen would be needed.
- Later frames were compared the same way and are not conclusive.

The recompiler also has a scanner for your dump, `dcp_scan <eboot.bin>` (build target `dcp_scan`): `--indirect --all` lists the 26 computed jumps whose jump table it could not prove, `--targets` adds what each table would hold read at the bound of its check (all entries are already compiled blocks), `--context` prints the blocks around each, and `--show-fn <addr>` prints a whole function. Their output is text derived from your game: read it, do not commit it.

## Performance checks

To compare runs (OpenGL against Metal, before and after a change) with the same play:

1. Record a route once, from a copy of your saves so the start is always the same: `DCP_USER_DIR=<copy> DCP_RECORD_INPUT=route.txt ./play-mac.sh <dump>`. It writes one line per change of what the game read from the pad (buttons and the left stick as an edge; the right stick, analog triggers and the touchpad are not kept).
2. Replay it, with frame statistics on, once per setup: `DCP_STATS=1 DCP_USER_DIR=<copy> ./play-mac.sh <dump> --input route.txt --renderer gpu 2> run-metal.log` (`--renderer gl` for OpenGL).
3. `python3 linux-port/tests/perf_report.py --from-vblank 1500 run-gl.log run-metal.log` counts the windows below 55, 45 and 30 fps, the slowest frame times, the render cost and the BC7 decodes done on the CPU.

A replay can drift from the recording, because the game's state depends on timing (see above). Measured on a 7 minute route (title, town, a quest), two OpenGL replays of the same script agreed with each other only early on (20% of the pixels differed at vblank 3000, 2-4% at 10000 and 20000) and were on different screens by vblank 27400 (86%); neither followed the recording, which paused and chose another character. A long scripted route is therefore **not** a reliable benchmark. Use it only to look at frame statistics of one run, never to compare two setups; look at the end of the run to see where it arrived. A single stall of 140 ms shows up as one window near 47 fps.

### Slow frames

With `DCP_STATS=1` the log also names where a hitch went, one line each, so a dip can be traced instead of guessed:

- `slow v<vblank> gap N ms = take + draw + present`: a frame later than 25 ms after the previous one. `take` is the wait for the game thread, `draw` the replay into the device, `present` the swap.
- `backend v<vblank>`: a replay over 15 ms, with the slowest single draw. `slowpart ...`, `upload ...`, `pipeline ...` and `submit ...` lines show what that draw or the GPU submit was doing.

Measured on Metal (M2 Pro, about 10 minutes of play per run, six runs): most slow frames are one missed vblank (25-33 ms). The ones over 40 ms (6 to 24 per run, 2-3 frames each) come from the game thread (`take`) or from **one** draw taking 40-45 ms inside `Backend::texture()` (`render/backend.cpp`), the lookup of a texture the game has not had uploaded yet. Ruled out: the GPU (a submit never waited on a fence), Metal pipeline creation (7 per session, one of 107 ms), render target creation, and the texture upload itself (6 ms for 4096x4096). `gnm_detile` of a 4096x4096 BC7 takes 5-9 ms on its own (synthetic), so the rest of the 40 ms is in what is not yet timed: `texwatch::protect`, `readable()` or the first reads of the game's memory. That code is shared with the OpenGL renderer.

### Render device micro-benchmark

`dcp_bench` runs the same render devices the game uses (OpenGL, and SDL GPU, which is Metal on a Mac) on synthetic data, so it needs no game files and gives repeatable numbers:

```sh
cmake -S linux-port -B build -DDCP_RECOMPILED=ON && cmake --build build --target dcp_bench
./build/dcp_bench --renderer gl      # OpenGL (BC7 is decoded on the CPU on a Mac)
./build/dcp_bench --renderer gpu     # SDL GPU (Metal on a Mac)
```

It uploads BC7 textures of 64 to 2048 pixels (time of the call, which is what holds up the render thread, and time until the pixels can be used) and runs a frame of 900 textured draws. Each result line also says how much of the target is not black, so a run that drew nothing is visible. M2 Pro, one 2048x2048 BC7 upload: OpenGL 34 ms, Metal 0.2 ms; a frame of 900 draws: OpenGL 1.9 ms, Metal 0.4 ms. It measures the cost of the two paths, not what causes a given dip in the game.

## Online

Online play is upstream's. On one Mac you can test it with two copies of the game:

```sh
cd linux-port
./play-mac-online-test.sh /path/to/your/dump/CUSA10454
```

It starts a local lobby and two game copies (keyboard and mouse in one, gamepad in the other). Separate cameras (`own_camera`) apply from the start of a real adventure, not in the first screens (stables, lobby).

## Versions

The fork numbers its releases `<upstream version>-mac.<n>` (for example `1.1-mac.1`, tag `v1.1-mac.1`) and lists them in [CHANGELOG.md](CHANGELOG.md). The revision lives in `OPENCROWN_MAC_REVISION` (`linux-port/CMakeLists.txt`); `OPENCROWN_VERSION` stays upstream's, so merging upstream keeps working.

Releases are made by hand (the repository is private, and macOS runners are not worth the minutes):

1. Raise `OPENCROWN_MAC_REVISION` and add its entry to `docs/CHANGELOG.md`, in a pull request merged into `main`.
2. On an up-to-date `main`: `git tag v<upstream>-mac.<n>` and `git push origin <tag>`.
3. `cd linux-port && sh packaging/make-app-mac.sh` writes `dist/OpenCrown-<upstream>-mac.<n>.dmg` and `dist/OpenCrown-<upstream>-mac.<n>-macos-arm64.zip` (for RecompLauncher).
4. `gh release create <tag> dist/OpenCrown-<upstream>-mac.<n>.dmg dist/OpenCrown-<upstream>-mac.<n>-macos-arm64.zip -R Alountk/OpenCrown-MAC -t "OpenCrown <upstream>-mac.<n>" -F <notes>`, with the changelog entry as notes.

## Keeping up with upstream

The remotes are `origin` (this fork) and `upstream` (Nezara/OpenCrown-PC). **Never push or open a pull request to `upstream`.**

Most of the fork's work is in new files (`linux-port/recomp/`, `play-mac*.sh`, the launcher's controller view and tests), which upstream cannot conflict with. Where the fork edits files upstream also has, conflicts are possible:

| Area | Files |
| --- | --- |
| Build | `linux-port/CMakeLists.txt`, `linux-port/build.sh`, `.gitignore` |
| HLE | `linux-port/src/hle/` (`gnm.cpp`, `np.cpp`, `matching2.cpp`, `own_camera.cpp`, `skip_offers.cpp`, `confirm_button.cpp`, `kernel/`) |
| Loader | `linux-port/src/loader/` |
| Network | `linux-port/src/net/` |
| Renderer | `linux-port/src/render/` |
| Game runner and launcher | `linux-port/tools/dcp_run/`, `linux-port/tools/launcher/` |

To bring in upstream changes without breaking what works:

1. Start from a clean `main` and tag it: `git tag mac-before-sync-<date>`.
2. `git fetch upstream`, then look at `git log --oneline main..upstream/main`.
3. Branch (`sync/upstream-<date>`) and `git merge upstream/main`. Merge, do not rebase, so the history stays readable.
4. Resolve conflicts keeping the macOS behaviour (it is guarded with `__APPLE__`, so Linux and Windows stay as upstream has them).
5. Build, run the tests (`ctest`), and play from the title screen to a level with `play-mac.sh` before opening the pull request into `main`. On Apple Silicon, `cpu_compat` is not run (it needs x86-64) and `test_net` has a timing check that can flake; both are known and unrelated.

If the result is wrong, `git reset --hard mac-before-sync-<date>` on the sync branch (or just delete the branch) puts everything back.

## Legal

See [NOTICE.md](NOTICE.md) for what is Nezara's and what is under the MIT licence.

This is a hobby project, not affiliated with or endorsed by Vanillaware, Atlus, Sony or the upstream author. The upstream author gave permission for a Mac version and for release builds, on two conditions this fork keeps: credit to OpenCrown and its author (above, and in every release), and the public lobby as the default, so the player base is not split. There is no formal licence file upstream; the permission was given by message.
