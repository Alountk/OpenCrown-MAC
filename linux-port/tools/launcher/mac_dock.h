// macOS: one Dock icon while playing. The launcher steps aside (window hidden, out of the Dock) once the game's own
// window is up, and comes back when the game ends. play-mac.sh builds first (minutes the first time, the launcher
// stays visible) and then execs dcp_run in the same process, so "the game is up" = the child's name is dcp_run.
#pragma once

#ifdef __APPLE__
#include <libproc.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <sys/types.h>

#include <cstring>

namespace dcp::launcher::mac_dock {

// True once the child process runs dcp_run (play-mac.sh has exec'd it).
inline bool game_window_up(pid_t pid) {
    char name[64] = {};
    return pid > 0 && proc_name(pid, name, sizeof name) > 0 && std::strcmp(name, "dcp_run") == 0;
}

// NSApplicationActivationPolicyRegular (0: Dock icon, menu bar) or Accessory (1: neither).
inline void set_in_dock(bool in_dock) {
    using MsgId = id (*)(id, SEL);
    using MsgLong = void (*)(id, SEL, long);
    using MsgBool = void (*)(id, SEL, signed char);
    id app = reinterpret_cast<MsgId>(objc_msgSend)(reinterpret_cast<id>(objc_getClass("NSApplication")),
                                                   sel_registerName("sharedApplication"));
    if (!app) return;
    reinterpret_cast<MsgLong>(objc_msgSend)(app, sel_registerName("setActivationPolicy:"), in_dock ? 0 : 1);
    if (in_dock) reinterpret_cast<MsgBool>(objc_msgSend)(app, sel_registerName("activateIgnoringOtherApps:"), 1);
}

}  // namespace dcp::launcher::mac_dock
#endif
