// Per-gamepad button remap: which physical button of a pad acts as each game button. Shared by dcp_run (applies it) and the
// launcher (edits it). No SDL here, so tests can use it. Saved in pad_buttons.ini (user dir):
//   [serial:a4-ae-11-7f-1f-f6]      the pad's own serial, when SDL reports one
//   [model:045e:02e0#2]             else vendor:product and the pad's order among pads of that model
//   cross = east                    game button = physical button (SDL position names: south east west north, ...)
// A pad without a section (or a line) keeps the default: every game button on its own physical button.
#pragma once
#include <array>
#include <cctype>
#include <cstdio>
#include <map>
#include <sstream>
#include <string>

namespace dcp::padremap {

// Game buttons, and the physical buttons a pad can offer, in the same order: the default maps each to itself.
enum Btn { Cross, Circle, Square, Triangle, L1, R1, L2, R2, L3, R3, Options, Touchpad, DpadUp, DpadDown, DpadLeft, DpadRight, kBtnCount };
inline constexpr const char* kBtnNames[kBtnCount] = {"cross", "circle", "square", "triangle", "l1", "r1", "l2", "r2",
                                                     "l3", "r3", "options", "touchpad", "dpad_up", "dpad_down", "dpad_left", "dpad_right"};
inline constexpr const char* kSrcNames[kBtnCount] = {"south", "east", "west", "north", "leftshoulder", "rightshoulder",
                                                     "lefttrigger", "righttrigger", "leftstick", "rightstick", "start", "back",
                                                     "dpup", "dpdown", "dpleft", "dpright"};

using Map = std::array<int, kBtnCount>;  // game button -> physical button index

inline std::string lower(std::string s) {
    for (char& c : s) c = char(std::tolower((unsigned char)c));
    return s;
}
inline std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}
inline int index_of(const char* const* names, const std::string& n) {
    const std::string k = lower(trim(n));
    for (int i = 0; i < kBtnCount; ++i)
        if (k == names[i]) return i;
    return -1;
}
inline int btn_index(const std::string& n) { return index_of(kBtnNames, n); }
inline int src_index(const std::string& n) { return index_of(kSrcNames, n); }

inline Map identity() {
    Map m{};
    for (int i = 0; i < kBtnCount; ++i) m[size_t(i)] = i;
    return m;
}

// The pad's id in the file. `ordinal` = 1-based order among the connected pads with the same vendor:product.
inline std::string pad_id(const std::string& serial, unsigned vendor, unsigned product, int ordinal) {
    if (!serial.empty()) return "serial:" + lower(serial);
    char b[48];
    std::snprintf(b, sizeof b, "model:%04x:%04x#%d", vendor, product, ordinal);
    return b;
}

struct Store {
    std::map<std::string, Map> pads;

    Map get(const std::string& id) const {
        auto it = pads.find(id);
        return it == pads.end() ? identity() : it->second;
    }
    void set(const std::string& id, int btn, int src) {
        if (btn < 0 || btn >= kBtnCount || src < 0 || src >= kBtnCount) return;
        Map m = get(id);
        m[size_t(btn)] = src;
        pads[id] = m;
    }
    void reset(const std::string& id) { pads.erase(id); }
};

inline Store parse(const std::string& text) {
    Store s;
    std::istringstream in(text);
    std::string line, id;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        if (line[0] == '[') {
            id = line.back() == ']' ? line.substr(1, line.size() - 2) : "";
            continue;
        }
        const size_t eq = line.find('=');
        if (id.empty() || eq == std::string::npos) continue;
        const int b = btn_index(line.substr(0, eq)), src = src_index(line.substr(eq + 1));
        if (b >= 0 && src >= 0) s.set(id, b, src);
    }
    return s;
}

inline std::string to_text(const Store& s) {
    std::string out = "# Per-gamepad button remap (written by the launcher). game button = physical button. Delete a section to restore it.\n";
    const Map def = identity();
    for (const auto& [id, m] : s.pads) {
        if (m == def) continue;
        out += "\n[" + id + "]\n";
        for (int b = 0; b < kBtnCount; ++b)
            if (m[size_t(b)] != b) out += std::string(kBtnNames[b]) + " = " + kSrcNames[m[size_t(b)]] + "\n";
    }
    return out;
}

}  // namespace dcp::padremap
