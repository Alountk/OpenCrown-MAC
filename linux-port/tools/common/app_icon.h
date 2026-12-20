// OpenCrown's own icon for a window (macOS: SDL also makes it the Dock icon). The launcher points DCP_APP_ICON at
// packaging/AppIcon.png (in the app bundle's source tree, or the tree it was built from); dcp_run and the Custom Sprite
// editor inherit it. The game's store art (sce_sys/icon0.png) is never used as an icon: it is not ours to show.
#pragma once

#include <SDL3/SDL.h>

#include <cstdlib>

namespace dcp::app_icon {

inline constexpr const char* kEnv = "DCP_APP_ICON";

// Sets the icon from the PNG at `path`; false when the path is empty or the file does not load.
inline bool set_from(SDL_Window* win, const char* path) {
    if (!win || !path || !*path) return false;
    SDL_Surface* s = SDL_LoadPNG(path);
    if (!s) return false;
    const bool ok = SDL_SetWindowIcon(win, s);  // copies the pixels
    SDL_DestroySurface(s);
    return ok;
}

// Sets the icon from DCP_APP_ICON (no-op when it is unset, and everywhere but macOS: Linux keeps upstream's icons).
inline bool set_from_env(SDL_Window* win) {
#ifdef __APPLE__
    return set_from(win, std::getenv(kEnv));
#else
    (void)win;
    return false;
#endif
}

}  // namespace dcp::app_icon
