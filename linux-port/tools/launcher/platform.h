// Platform glue of the launcher: what differs between Linux and macOS (spawning children, the "open this folder" program, the
// path of the running binary).
#pragma once
#include <limits.h>
#include <spawn.h>
#include <unistd.h>

#include <initializer_list>
#include <functional>
#include <cstdlib>
#include <string>
#include <vector>

#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

namespace dcp::launcher {

// The child gets only the descriptors it is explicitly given: fds 0-2 as set up by the caller's file actions, plus `keep` (the
// stdio fds the caller did not redirect, inherited from the launcher). Linux: close everything from fd 3 up. macOS has no
// closefrom file action: POSIX_SPAWN_CLOEXEC_DEFAULT closes everything not listed, so `keep` is listed explicitly.
inline void keep_only_stdio(posix_spawn_file_actions_t* fa, posix_spawnattr_t* attr, std::initializer_list<int> keep) {
#ifdef __APPLE__
    short flags = 0;
    posix_spawnattr_getflags(attr, &flags);
    posix_spawnattr_setflags(attr, short(flags | POSIX_SPAWN_CLOEXEC_DEFAULT));
    for (int fd : keep) posix_spawn_file_actions_addinherit_np(fa, fd);
#else
    (void)attr, (void)keep;
    posix_spawn_file_actions_addclosefrom_np(fa, 3);
#endif
}

// macOS: the Play button's child (play-mac.sh) starts builds and the game itself, so it leads a process group of its own and Stop
// signals that whole group. Elsewhere the child (dcp_run) is the game and stays in the launcher's group.
inline void own_process_group(posix_spawnattr_t* attr, bool mac) {
    if (!mac) return;
    short flags = 0;
    posix_spawnattr_getflags(attr, &flags);
    posix_spawnattr_setflags(attr, short(flags | POSIX_SPAWN_SETPGROUP));
    posix_spawnattr_setpgroup(attr, 0);
}

// What to pass to kill() to stop the child `pid` started with own_process_group(attr, mac).
inline pid_t stop_target(pid_t pid, bool mac) { return mac ? -pid : pid; }

// The program that opens a folder, file or URL in the desktop's default application.
inline const char* opener_program() {
#ifdef __APPLE__
    return "open";
#else
    return "xdg-open";
#endif
}

// Absolute path of the running binary.
inline std::string self_exe_path() {
    char buf[PATH_MAX];
#ifdef __APPLE__
    uint32_t n = sizeof buf;
    char raw[PATH_MAX];
    if (_NSGetExecutablePath(raw, &n) != 0 || !realpath(raw, buf)) return "";
    return buf;
#else
    ssize_t n = readlink("/proc/self/exe", buf, sizeof buf - 1);
    return n > 0 ? std::string(buf, size_t(n)) : "";
#endif
}

// The folder part of a path: "/a/b/c" -> "/a/b", "/c" -> "/", "c" -> ".".
inline std::string dir_of(const std::string& path) {
    const size_t slash = path.find_last_of('/');
    return slash == std::string::npos ? "." : slash == 0 ? "/" : path.substr(0, slash);
}

// The command the Play button runs, `flags` being the dcp_run options chosen in the launcher. Linux: dcp_run next to the launcher.
// macOS: the game code has to be recompiled from the user's dump first, which play-mac.sh does (and then starts dcp_run with the
// same options, --renderer included); it takes the dump folder.
inline std::vector<std::string> game_command(bool mac, const std::string& exe_dir, const std::string& source_dir,
                                             const std::string& eboot, const std::vector<std::string>& flags) {
    std::vector<std::string> cmd;
    if (!mac) {
        cmd = {exe_dir + "/dcp_run", eboot};
        cmd.insert(cmd.end(), flags.begin(), flags.end());
        return cmd;
    }
    // A game package goes to play-mac.sh as it is (it unpacks it); an eboot stands for its folder.
    const bool pkg = eboot.size() > 4 && (eboot.compare(eboot.size() - 4, 4, ".pkg") == 0 || eboot.compare(eboot.size() - 4, 4, ".PKG") == 0);
    cmd = {source_dir + "/play-mac.sh", pkg ? eboot : dir_of(eboot)};
    cmd.insert(cmd.end(), flags.begin(), flags.end());
    return cmd;
}

// The source tree that holds play-mac.sh: inside an app bundle (the launcher in Contents/MacOS, the tree in Contents/Resources/linux-port) when
// it is there, so the app does not depend on where it was built; else `built_from`, the tree the launcher was built from. `exists` tells whether
// a file is there.
inline std::string mac_source_dir(const std::string& exe_dir, const std::string& built_from,
                                  const std::function<bool(const std::string&)>& exists) {
    const std::string bundled = exe_dir + "/../Resources/linux-port";
    return exists(bundled + "/play-mac.sh") ? bundled : built_from;
}

// The self-updater (net/update.h): upstream's AppImage releases on Linux, this fork's macos-arm64.zip releases on macOS (the app replaces itself
// when it runs from a writable .app bundle; otherwise the Update page points to the release page).
inline bool updater_supported(bool) { return true; }

// "/Applications/OpenCrown.app/Contents/MacOS/opencrown-launcher" -> "/Applications/OpenCrown.app"; "" when the binary is not inside an app bundle.
inline std::string app_bundle_of(const std::string& exe) {
    const std::string tail = ".app/Contents/MacOS/";
    const size_t at = exe.rfind(tail);
    if (at == std::string::npos || at == 0 || exe.find('/', at + tail.size()) != std::string::npos) return "";
    return exe.substr(0, at + 4);
}

// Touch screen, Steam Deck trackpads and "mouse buttons press game buttons" (a Steam Deck setting) are for Linux handhelds, not a Mac.
inline bool deck_touch_options(bool mac) { return !mac; }

// "Report a Bug" sends the report to the lobby server (upstream's by default), which is not where a bug of the macOS fork belongs, and the
// fork has no public tracker of its own yet: the page is not shown on macOS.
inline bool bug_report_page(bool mac) { return !mac; }

// The lines of play-mac.sh's own output that mark a step ("+ command" echoes and "play-mac:" messages). A build floods the log with
// compiler progress lines, which would push these out of any fixed-size tail.
inline bool is_phase_marker(const std::string& line) { return line.rfind("+ ", 0) == 0 || line.rfind("play-mac:", 0) == 0; }

// The last (at most 40) marker lines of a log, in order.
inline std::vector<std::string> phase_markers(const std::vector<std::string>& lines) {
    std::vector<std::string> out;
    for (const std::string& l : lines)
        if (is_phase_marker(l)) out.push_back(l);
    if (out.size() > 40) out.erase(out.begin(), out.end() - 40);
    return out;
}

// What the launcher says while play-mac.sh is working, from the last lines of its log: the latest phase marker wins. Empty when the
// log has no marker (plain dcp_run) or the script has already started the game.
inline std::string play_phase(const std::vector<std::string>& lines) {
    auto has = [](const std::string& l, const char* what) { return l.find(what) != std::string::npos; };
    for (size_t i = lines.size(); i-- > 0;) {
        const std::string& l = lines[i];
        if (l.rfind("+ ", 0) == 0 && has(l, "dcp_run ") && !has(l, "--build") && !has(l, "cmake")) return "";
        if (l.rfind("+ ", 0) == 0 && has(l, "--build") && has(l, "--target dcp_run")) return "Building the game for this Mac...";
        if (l.rfind("play-mac: unpacking", 0) == 0) return "Unpacking your game package (first run only)...";
        if (l.rfind("play-mac: recompiling", 0) == 0) return "Recompiling your game (first run only, a few minutes)...";
        if (l.rfind("+ ", 0) == 0 && has(l, "--build") && has(l, "--target dcp_recompile")) return "Preparing the recompiler...";
    }
    return "";
}

// Ninja's progress line "[done/total] ...": true and the two numbers when `line` is one. Make's "[ 98%]" lines are not.
inline bool ninja_progress(const std::string& line, int* done, int* total) {
    if (line.size() < 5 || line[0] != '[') return false;
    size_t i = 1;
    auto number = [&](int* out) {
        size_t start = i;
        long v = 0;
        while (i < line.size() && line[i] >= '0' && line[i] <= '9' && i - start < 7) v = v * 10 + (line[i++] - '0');
        *out = int(v);
        return i > start;
    };
    int d = 0, t = 0;
    if (!number(&d) || i >= line.size() || line[i++] != '/' || !number(&t) || i >= line.size() || line[i] != ']') return false;
    if (t <= 0 || d > t) return false;
    *done = d, *total = t;
    return true;
}

// What the play bar shows while play-mac.sh prepares the game: the step it is on (of 3), a sentence for it, and how far it is (0..1, or
// negative when unknown: only the build steps tell, through `ninja_line`, the latest Ninja line since the last marker).
struct PlayProgress {
    int step = 0, steps = 3;
    std::string text;
    float fraction = -1;
};
inline PlayProgress play_progress(const std::vector<std::string>& markers, const std::string& ninja_line) {
    PlayProgress p;
    const std::string phase = play_phase(markers);
    if (phase.empty()) return p;
    // A package is unpacked first (its own step, with a percentage); a dump folder has no such step.
    int unpacked = -1;
    bool unpack = false;
    for (const std::string& l : markers) {
        if (l.rfind("play-mac: unpacking", 0) != 0) continue;
        unpack = true;
        const size_t pc = l.rfind('%');
        if (pc != std::string::npos && pc > 0 && l.back() == '%' && l.find("into") == std::string::npos) {
            size_t b = pc;
            while (b > 0 && l[b - 1] >= '0' && l[b - 1] <= '9') --b;
            if (b < pc && pc - b <= 3) unpacked = std::atoi(l.substr(b, pc - b).c_str());
        }
    }
    const int shift = unpack ? 1 : 0;
    p.steps = 3 + shift;
    const char* name = nullptr;
    if (phase.rfind("Unpacking", 0) == 0) p.step = 1, name = "unpacking your game package (first run only)";
    else if (phase.rfind("Preparing", 0) == 0) p.step = 1 + shift, name = "preparing the recompiler";
    else if (phase.rfind("Recompiling", 0) == 0) p.step = 2 + shift, name = "recompiling your game (first run only)";
    else p.step = 3 + shift, name = "building the game for this Mac";
    const int build_step = 3 + shift, recompile_step = 2 + shift;
    // The chunks of the game's own generated code are millions of lines each: the counter waits on them at the end.
    auto generated = [&](const char* prefix) { return ninja_line.find(std::string("/gen/") + prefix + "_") != std::string::npos; };
    if (p.step == build_step && (generated("eboot") || generated("libc"))) name = "building your game's code, the slowest part";
    p.text = "Step " + std::to_string(p.step) + " of " + std::to_string(p.steps) + ": " + name;
    int d = 0, t = 0;
    if (phase.rfind("Unpacking", 0) == 0) {
        if (unpacked >= 0) p.fraction = float(unpacked) / 100.0f, p.text += " (" + std::to_string(unpacked) + "%)";
    } else if (p.step != recompile_step && ninja_progress(ninja_line, &d, &t)) {  // the recompiler prints no progress
        p.fraction = float(d) / float(t);
        p.text += " (" + std::to_string(d) + "/" + std::to_string(t) + ")";
    }
    return p;
}

}  // namespace dcp::launcher}  // namespace dcp::launcher
