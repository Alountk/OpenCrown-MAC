// Launcher window "Gamepad buttons": which physical button of each connected pad acts as each game button, saved per
// pad in pad_buttons.ini (pad_remap.h) and applied by dcp_run. Pads are told apart by their own serial when SDL reports
// one, else by model and order. Gamepad support is only initialised while the window is open.
#pragma once
#include <SDL3/SDL.h>
#include <imgui.h>

#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "../common/pad_remap.h"

namespace dcp {

class PadButtons {
public:
    void open(const std::string& path) {
        path_ = path;
        ready_ = SDL_InitSubSystem(SDL_INIT_GAMEPAD);
        message_ = ready_ ? "" : std::string("Controllers are unavailable: ") + SDL_GetError();
        // Pads that need the user's own mapping (Set up a gamepad...) are only listed once it is loaded.
        if (ready_) {
            const size_t cut = path_.find_last_of("/\\");
            if (cut != std::string::npos) SDL_AddGamepadMappingsFromFile((path_.substr(0, cut) + "/gamepad_mappings.txt").c_str());
        }
        std::ifstream f(path_);
        std::stringstream ss;
        ss << f.rdbuf();
        store_ = padremap::parse(ss.str());
        selected_ = 0, capture_ = -1, open_ = true;
        ImGui::OpenPopup(kTitle);
    }

    // Waiting for a press: launcher menus must not act on the controller meanwhile.
    bool capturing() const { return open_ && capture_ >= 0; }

    void draw(float scale, const ImVec4& dim) {
        if (!open_) return;
        ImGui::SetNextWindowSize(ImVec2(640 * scale, 620 * scale), ImGuiCond_Always);
        ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        if (!ImGui::BeginPopupModal(kTitle, nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove)) return;
        if (ready_) SDL_UpdateGamepads();
        const std::vector<Pad> pads = list_pads();
        if (!message_.empty()) ImGui::TextColored(dim, "%s", message_.c_str());
        if (pads.empty()) {
            capture_ = -1;
            ImGui::TextWrapped("No gamepad is connected. Connect one and it appears here.");
        } else {
            if (selected_ >= int(pads.size())) selected_ = 0, capture_ = -1;
            // The list is by index: if the pad being captured is gone or moved, drop the capture.
            if (capture_ >= 0 && pads[size_t(selected_)].id != capture_id_) capture_ = -1;
            ImGui::TextColored(dim, "Pick a gamepad, click a game button, then press the button you want for it. Esc cancels.");
            ImGui::SetNextItemWidth(-1);
            if (ImGui::BeginCombo("##pad", pads[size_t(selected_)].label.c_str())) {
                for (int i = 0; i < int(pads.size()); ++i)
                    if (ImGui::Selectable(pads[size_t(i)].label.c_str(), i == selected_)) selected_ = i, capture_ = -1;
                ImGui::EndCombo();
            }
            if (pads[size_t(selected_)].serial_known)
                ImGui::TextColored(dim, "Saved for this gamepad only.");
            else
                ImGui::TextColored(dim, "This gamepad has no serial number: saved by model and order (it follows the same slot if you swap two of them).");
            draw_table(pads[size_t(selected_)], scale);
        }
        ImGui::Spacing();
        if (ImGui::Button("Close")) close();
        ImGui::EndPopup();
    }

private:
    static constexpr const char* kTitle = "Gamepad buttons";

    struct Pad {
        SDL_Gamepad* g;
        std::string id, label;
        bool serial_known;
    };

    std::string path_, message_;
    bool ready_ = false, open_ = false, armed_ = false;
    int selected_ = 0, capture_ = -1;
    std::string capture_id_;  // pad the running capture belongs to
    padremap::Store store_;
    std::vector<SDL_Gamepad*> opened_;

    static const char* game_label(int b) {
        static const char* const k[padremap::kBtnCount] = {"Cross", "Circle", "Square", "Triangle", "L1", "R1", "L2", "R2", "L3", "R3",
                                                           "Options", "Touchpad", "D-pad up", "D-pad down", "D-pad left", "D-pad right"};
        return k[b];
    }
    static const char* phys_label(int s) {
        static const char* const k[padremap::kBtnCount] = {
            "Bottom button (Cross / A)", "Right button (Circle / B)", "Left button (Square / X)", "Top button (Triangle / Y)",
            "L1 / left bumper", "R1 / right bumper", "L2 / left trigger", "R2 / right trigger", "Left stick click",
            "Right stick click", "Options / Start / Menu", "Touchpad / Back / View", "D-pad up", "D-pad down", "D-pad left", "D-pad right"};
        return k[s];
    }

    // Is physical button `s` of the pad held (same reading as the game: triggers count past a threshold).
    static bool held(SDL_Gamepad* g, int s) {
        static const SDL_GamepadButton kBtn[padremap::kBtnCount] = {
            SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH,
            SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, SDL_GAMEPAD_BUTTON_INVALID,
            SDL_GAMEPAD_BUTTON_INVALID, SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK, SDL_GAMEPAD_BUTTON_START,
            SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_DOWN, SDL_GAMEPAD_BUTTON_DPAD_LEFT,
            SDL_GAMEPAD_BUTTON_DPAD_RIGHT};
        if (s == padremap::L2) return SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 8000;
        if (s == padremap::R2) return SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 8000;
        return SDL_GetGamepadButton(g, kBtn[s]);
    }

    std::vector<Pad> list_pads() {
        std::vector<Pad> out;
        if (!ready_) return out;
        int n = 0;
        SDL_JoystickID* ids = SDL_GetGamepads(&n);
        std::map<unsigned, int> seen;  // vendor:product -> pads of that model so far
        for (int i = 0; i < n; ++i) {
            SDL_Gamepad* g = SDL_GetGamepadFromID(ids[i]);
            if (!g && (g = SDL_OpenGamepad(ids[i]))) opened_.push_back(g);
            if (!g) continue;
            const unsigned v = SDL_GetGamepadVendor(g), p = SDL_GetGamepadProduct(g);
            const char* serial = SDL_GetGamepadSerial(g);
            const char* name = SDL_GetGamepadName(g);
            const bool known = serial && *serial;
            const int ordinal = ++seen[v << 16 | p];
            char label[160];
            std::snprintf(label, sizeof label, "%d: %s%s%s", i + 1, name ? name : "Gamepad", known ? "  " : "", known ? serial : "");
            out.push_back({g, padremap::pad_id(known ? serial : "", v, p, ordinal), label, known});
        }
        SDL_free(ids);
        return out;
    }

    void save() {
        std::ofstream f(path_, std::ios::trunc);
        if (f) f << padremap::to_text(store_);
        f.close();
        message_ = f.fail() ? "Could not save " + path_ : "";
    }

    void draw_table(const Pad& pad, float scale) {
        const padremap::Map map = store_.get(pad.id);
        // Capture: wait until every button is released, then the first press is the new button.
        if (capture_ >= 0) {
            bool any = false;
            int pressed = -1;
            for (int s = 0; s < padremap::kBtnCount; ++s)
                if (held(pad.g, s)) any = true, pressed = pressed < 0 ? s : pressed;
            if (!any) armed_ = true;
            if (armed_ && pressed >= 0) {
                store_.set(pad.id, capture_, pressed);
                save();
                capture_ = -1;
            } else if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                capture_ = -1;
            }
        }
        if (ImGui::BeginTable("##map", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY, ImVec2(0, 400 * scale))) {
            ImGui::TableSetupColumn("Game button", ImGuiTableColumnFlags_WidthFixed, 130 * scale);
            ImGui::TableSetupColumn("Pressed on this gamepad");
            ImGui::TableHeadersRow();
            for (int b = 0; b < padremap::kBtnCount; ++b) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::AlignTextToFramePadding();
                ImGui::TextUnformatted(game_label(b));
                ImGui::TableNextColumn();
                const bool waiting = capture_ == b;
                std::string text = waiting ? "Press a button..." : phys_label(map[size_t(b)]);
                if (!waiting && map[size_t(b)] != b) text += "  (changed)";
                ImGui::PushID(b);
                if (ImGui::Button((text + "###b").c_str(), ImVec2(-1, 0))) capture_ = waiting ? -1 : b, armed_ = false, capture_id_ = pad.id;
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        if (ImGui::Button("Restore this gamepad's defaults")) {
            store_.reset(pad.id);
            save();
            capture_ = -1;
        }
    }

    void close() {
        for (SDL_Gamepad* g : opened_) SDL_CloseGamepad(g);
        opened_.clear();
        if (ready_) SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
        ready_ = false, open_ = false, capture_ = -1;
        ImGui::CloseCurrentPopup();
    }
};

}  // namespace dcp
