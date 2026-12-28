# Changelog (macOS fork)

Versions are `<upstream version>-mac.<n>`, for example `1.1-mac.1`: the upstream release this fork is based on, then this fork's own revision (`OPENCROWN_MAC_REVISION` in `linux-port/CMakeLists.txt`). Tags are `v1.1-mac.1`. Upstream's own changes are not listed here.

This is a fork of [OpenCrown PC](https://github.com/Nezara/OpenCrown-PC) by Nezara, used with the author's permission. The loader, HLE, renderer, audio, input and online play are theirs.

## Unreleased

## 1.4.1-mac.1

- **Upstream 1.4.1 merged.** From OpenCrown 1.4.1:
  - **Player controllers:** Settings, Controls now chooses which controller each local player uses. With every player on Auto (the default) nothing changes. The game still numbers players in the order they join. The per-gamepad button remap follows each controller.
  - **Online:** separate cameras no longer leave a player unable to move forward, the camera in the Ancient Dragon fight is fixed (a new site hook in the arm64 build), and players who cannot reach each other directly are relayed by the OpenCrown server (both need this version).
  - **Sound:** upstream's crackle fix is for its Linux pacing. macOS keeps its own pacing, thread priority and queue size (the fix for voice dropouts) and takes only the diagnostics: logging off the mixer thread and the break / clipping figures.
  - One upstream relay test needs a second loopback address and is skipped on macOS.
  - Checked on macOS only: build, unit tests, a short play session with sound and two clients online on one Mac. Not yet checked: the Ancient Dragon fight, the relay, choosing player controllers with physical pads.
- **Install with Homebrew.** `brew install --cask alountk/tap/opencrown` installs the latest release from [Alountk/homebrew-tap](https://github.com/Alountk/homebrew-tap), which follows new releases daily. Checked: install and uninstall into a temporary folder. Not checked: the first open of that copy, and a `brew` upgrade.

## 1.4-mac.6

- **Runs on macOS 14 (Sonoma) or later.** The app's programs were built for the Mac that made the release (1.4-mac.5 needed macOS 27.2) and now target macOS 14; the app also says so to macOS (`LSMinimumSystemVersion`). The game itself is still built on your Mac at the first Play. Only checked on macOS 27: the programs build for 14 with no availability warnings, but no older Mac has run them.
- **The package unpacker no longer needs OpenSSL.** `dcp_pkg` now uses Mbed TLS, which the build already downloads, instead of Homebrew's OpenSSL. That OpenSSL was built for the newest macOS only, and the first Play asked for it too: on a Mac with only the Xcode command line tools and cmake, setting up the build failed. New tests check its hashes, AES and RSA against published vectors. Not checked with a real PKG.
- **RecompLauncher: `name` in `recomplauncher.json`.** A build added by hand from a folder (Developer tools) now shows as OpenCrown; RecompLauncher's own check asked for it.

## 1.4-mac.5

- **RecompLauncher: OpenCrown's settings on the game's page.** RecompLauncher starts the game without OpenCrown's launcher, so its settings are now on the game's page there: language (the Mac's by default), display, window size, 4K rendering, render resolution, VSync, FSR, sharpening, renderer, allies that cook and their pace, vibration, the confirm button, server, separate cameras, room chat and UPnP. The player name and a server of your own stay out (RecompLauncher has no text fields). Checked with the script's tests and `dcp_run --dry` for the options it gets; not checked inside RecompLauncher itself.
- **RecompLauncher: logs with crash reports, and the requirements on the game's page.** Under RecompLauncher the game's output now also goes to `recompdata/user/logs/last_run.log` (the two runs before it are kept) and the build's to `prepare.log`, so a crash report carries the log; an **Open Logs Folder** button opens them. The game's page lists what the build needs (Apple Silicon, the Xcode command line tools, cmake, about 6 GB to unpack a PKG). Checked with the script's tests and RecompLauncher's schema; not checked inside RecompLauncher itself.

## 1.4-mac.4

- The README's RecompLauncher badge links to OpenCrown's page there (`recomplauncher.com/game/opencrown-mac`) now that it is listed.
- **The first start speaks your Mac's language.** With no settings yet, the launcher and the game start in the first of the Mac's preferred languages that they have (English, French, Spanish, German, Italian), and in English otherwise. A language already chosen is kept. Checked by hand on a Mac set to Spanish: an empty profile opens the launcher in Spanish and saves it; a saved English stays English. The other fallbacks (a later preferred language, none supported) are covered by unit tests only, and the game's language on a first start was not checked by hand.

## 1.4-mac.3

- **The launcher speaks the game's languages.** The Language selector moved from Settings > Display to the Game page, and now also changes the launcher itself (English, French, Spanish, German, Italian), at once. The game still changes the next time it starts. Low-level error details, the Custom Sprite editor and the release notes stay in English.

## 1.4-mac.2

- **OpenCrown's own icon everywhere.** The launcher no longer takes the game's store art (`sce_sys/icon0.png`) as its Dock icon; the launcher, the game and the Custom Sprite editor all show OpenCrown's icon (`packaging/AppIcon.png`, passed to the game and the editor in `DCP_APP_ICON`).
- **One Dock icon while playing.** Once the game's window is up the launcher hides and leaves the Dock; it comes back when the game ends. While the first Play recompiles, the launcher stays visible with its progress.

## 1.4-mac.1

- **Based on OpenCrown 1.4.** Upstream published its source under GPL-2.0-or-later; this fork now carries its `LICENSE`.
- **Everything from upstream 1.4 now runs on the Mac too.** Each feature was rebuilt on the recompiled build's site hooks instead of upstream's x86 code patches:
  - **Helmet off.**
  - **Customize**: custom colours and Custom Sprite.
  - **Transmogrify**: Morgan's shop row.
  - **Allies cook in camp**: with its speed slider.
  - **Separate cameras**: the camera fixes from upstream 1.2.1 for the Gargoyle and Ancient Dragon fights.
- **The launcher shows their options on macOS again**, including the **Custom Sprite...** button.
- **Custom Sprite editor for macOS.** It ships inside `OpenCrown.app`. Apple's OpenGL has no BC7, so the editor decodes the game's textures on the CPU.
- **For testers: `DCP_DEV_CAMP=end`.** Every dungeon stage ends in its area's camp, with your allies (host or offline only). `DCP_DEV_CAMP=1` goes to the camp when you leave town, but with no allies.
- **The first Play recompiles the game code once**, about 4 minutes, because the hook list changed.
- **Checked by hand on an M2 Pro:**
  - title, a level, gamepad and a clean exit
  - helmet off
  - custom colours and a Custom Sprite in game
  - transmog in Morgan's shop
  - allies cooking in the camp
  - the Custom Sprite editor: load, export, import, install, and starting it from the launcher button (development build)
- **Not checked:**
  - online play with two clients on this version (cameras, Customize, transmog)
  - the editor started from the packaged app
  - Macs other than an M2 Pro

## 1.2-mac.5

- **Update from the launcher.** The **Update** page now exists on macOS: it checks this fork's releases, shows what is new and **Download and install** replaces the app in place (SHA-256 and code signature checked, nothing changed if it fails), then restarts. The check at start can be switched off there.
- **Per-gamepad button remap.** **Gamepad buttons...** on the Controls page lists the connected gamepads and lets you choose which physical button each game button uses, separately for every pad (`pad_buttons.ini`). Pads are told apart by serial number when they have one, otherwise by model and connection order. Without the file nothing changes. No recompile is needed.
- **The controller drawing.** Controls always shows the PlayStation controller; **Gamepad buttons...** shows the one of the pad you edit (Xbox's for an Xbox pad).
- The recompiled game code is unchanged, so your recompiled dump is reused.
- Not checked: Macs other than an M2 Pro; an Xbox One pad over Bluetooth reports no serial; installing an update from `/Applications` (tried in a copy elsewhere).

## 1.2-mac.4

- **RecompLauncher support.** The release also carries a `macos-arm64.zip` with the app, `opencrown-rl.sh` and `recomplauncher.json`: [RecompLauncher](https://recomplauncher.com) asks for your CUSA10454 folder or PKG, builds the game from it and starts it, keeping saves and settings in its own data folder (see `docs/MAC.md`).
- **Fixed: the game would not build when the app was in a folder whose path has spaces.**
- **Fixed: a package that failed to unpack half way could be installed anyway.**
- Not checked: inside RecompLauncher itself (its developer tools need a verified account), and a PKG through it. The script was run by hand from an unzipped copy, with an unpacked game folder.

## 1.2-mac.3

- **Install from the game package.** The launcher's Game page and `play-mac.sh` take your own fake `.pkg` as well as an already unpacked folder. The first Play unpacks it once (about 6 GB) into `~/Library/Application Support/OpenCrown/game`, or into the folder you pick, on any disk. A cancelled unpack leaves no half install, and a disk that is too small is refused before it starts. Nothing to install: the unpacker (`dcp_pkg`) ships inside the app. It is a separate GPL-2.0-or-later program, see `docs/NOTICE.md`.
- The second warning when you choose not to skip a story or tutorial offer (the online one) is now shown in French, Spanish, German and Italian, following the game language. It was English only.
- Tools: `DCP_TRACE_MSG` logs which message ids and callers the game uses, `dcp_scan` gained lookups, and `DCP_STATS` names where a slow frame went (see `docs/MAC.md` and `docs/TITLE_MENU.md`).
- The first Play after updating recompiles the game code once (a hook list changed), about 4 minutes.
- Not checked: the fake `.pkg` of other releases (only two were tried), and other Macs than an M2 Pro.

## 1.2-mac.2

- **Metal is now the default renderer.** The game draws through SDL GPU on Metal (MSL shaders generated from the SPIR-V) instead of OpenGL. On an M2 Pro it removes the CPU decoding of BC7 textures that held up the render thread (frame hitches of up to 160 ms) and cuts the render cost per frame to about a fifth; in a play session windows below 55 fps went from 13% to 3%. OpenGL is still there: pick it in Settings > Renderer, or run `play-mac.sh <dump> --renderer gl`.
- The launcher shows Renderer, FSR 1 upscaling and Sharpening on macOS, and the renderer you pick now reaches the game (before, `play-mac.sh` forced OpenGL).
- Not checked: pixels in a level against OpenGL (only the first screens, identical up to animation), and Macs other than an M2 Pro. If something looks wrong on Metal, choose OpenGL and tell us what you saw.
- Tools: `DCP_RECORD_INPUT` records pad input to a script, `tests/perf_report.py` summarises `DCP_STATS` logs, `dcp_bench` benchmarks the two renderers without game data (see `docs/MAC.md`, Performance checks). The game logs CPU BC7 decodes of 5 ms or more.
- The recompiled game code is unchanged, so your recompiled dump is reused.

## 1.2-mac.1

- Based on upstream OpenCrown 1.2 (Transmogrify and Asia Vita support for Mobile; the Transmogrify source is not public yet, so it is not in this build). The recompiler and game code are unchanged, so your recompiled dump is reused.

## 1.1-mac.3

- Recompiler: `fxsave`, `fxrstor`, `fxtract` and segment register moves are now translated (checked against Rosetta). The first run after updating recompiles your dump again (a few minutes).
- New `tests/t7_compare.py`: runs your dump on arm64 and under Rosetta with the same scripted input and compares frames (see `docs/MAC.md`).

## 1.1-mac.2

- Fix: the launcher (and the app) kept its settings, logs and saves in `~/.local/share/OpenCrown` while the game started from a terminal used `~/Library/Application Support/OpenCrown`. Both now use the Library folder. Existing data is not moved: copy it by hand from the old folder (keep a copy of the saves already in the new one).

## 1.1-mac.1

First numbered release of the macOS port: Dragon's Crown Pro runs natively on Apple Silicon by statically recompiling your own dump.

- Recompiler (x86-64 to C++), runtime and native arm64 build; first boot, rendering (GL over Metal), audio and saves.
- `play-mac.sh`: one command from your dump to the game (first run recompiles and builds, later runs take seconds).
- Launcher on macOS with a 3-step progress bar, a visual controller view and controller setup.
- Gamepad works without focusing the window; hold touchpad click + Options for 2 seconds to quit.
- Online play on one Mac, including own camera and friend requests.
- `OpenCrown.app` with an icon and `OpenCrown-1.1-mac.1.dmg` (ad hoc signed, not notarized).
