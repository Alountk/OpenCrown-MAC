// The ImGui calls the launcher draws text with, translating it (i18n.h). Included last, after every ImGui header: from
// there on "ImGui::" in the launcher means this layer, so its pages stay as upstream writes them. imgui_raw:: is the
// real one, for text that must never be translated (folder and player names).
#pragma once

#include <cstdarg>
#include <cstring>
#include <string>
#include <vector>

#include "i18n.h"
#include "imgui.h"
#include "imgui_internal.h"

namespace imgui_raw = ::ImGui;

namespace dcp::ui {

using namespace ::ImGui;
namespace tr = dcp::i18n;

// "%s" shows a text made elsewhere: the text is translated. Any other format is translated itself.
#define DCP_UI_FORMAT(call_text, call_format)            \
    va_list ap;                                          \
    va_start(ap, fmt);                                   \
    if (std::strcmp(fmt, "%s") == 0) {                   \
        const std::string s = tr::text(va_arg(ap, const char*)); \
        call_text;                                       \
    } else {                                             \
        const char* f = tr::format(fmt);                 \
        call_format;                                     \
    }                                                    \
    va_end(ap)

IM_FMTARGS(1) inline void Text(const char* fmt, ...) {
    DCP_UI_FORMAT(::ImGui::TextUnformatted(s.c_str()), ::ImGui::TextV(f, ap));
}
IM_FMTARGS(2) inline void TextColored(const ImVec4& col, const char* fmt, ...) {
    DCP_UI_FORMAT(::ImGui::TextColored(col, "%s", s.c_str()), ::ImGui::TextColoredV(col, f, ap));
}
IM_FMTARGS(1) inline void TextWrapped(const char* fmt, ...) {
    DCP_UI_FORMAT(::ImGui::TextWrapped("%s", s.c_str()), ::ImGui::TextWrappedV(f, ap));
}
IM_FMTARGS(1) inline void SetTooltip(const char* fmt, ...) {
    DCP_UI_FORMAT(::ImGui::SetTooltip("%s", s.c_str()), ::ImGui::SetTooltipV(f, ap));
}
#undef DCP_UI_FORMAT

inline void TextUnformatted(const char* s) { ::ImGui::TextUnformatted(tr::format(s)); }
inline void SeparatorText(const char* s) { ::ImGui::SeparatorText(tr::label(s).c_str()); }
inline ImVec2 CalcTextSize(const char* s) {
    const std::string l = tr::label(s);
    return ::ImGui::CalcTextSize(l.c_str(), nullptr, true);
}

inline bool Button(const char* l, const ImVec2& size = ImVec2(0, 0)) { return ::ImGui::Button(tr::label(l).c_str(), size); }
inline bool SmallButton(const char* l) { return ::ImGui::SmallButton(tr::label(l).c_str()); }
inline bool Checkbox(const char* l, bool* v) { return ::ImGui::Checkbox(tr::label(l).c_str(), v); }
inline bool RadioButton(const char* l, bool on) { return ::ImGui::RadioButton(tr::label(l).c_str(), on); }
inline bool RadioButton(const char* l, int* v, int b) { return ::ImGui::RadioButton(tr::label(l).c_str(), v, b); }
inline bool Selectable(const char* l, bool sel = false, ImGuiSelectableFlags flags = 0, const ImVec2& size = ImVec2(0, 0)) {
    return ::ImGui::Selectable(tr::label(l).c_str(), sel, flags, size);
}
inline bool InputInt(const char* l, int* v, int step = 1) { return ::ImGui::InputInt(tr::label(l).c_str(), v, step); }
inline bool SliderInt(const char* l, int* v, int lo, int hi, const char* fmt = "%d") {
    return ::ImGui::SliderInt(tr::label(l).c_str(), v, lo, hi, tr::format(fmt));
}
inline bool SliderFloat(const char* l, float* v, float lo, float hi, const char* fmt = "%.3f") {
    return ::ImGui::SliderFloat(tr::label(l).c_str(), v, lo, hi, fmt);
}
inline bool Combo(const char* l, int* v, const char* const items[], int n) {
    std::vector<const char*> t;
    for (int i = 0; i < n; ++i) t.push_back(tr::format(items[i]));
    return ::ImGui::Combo(tr::label(l).c_str(), v, t.data(), n);
}
inline void TableSetupColumn(const char* l, ImGuiTableColumnFlags flags = 0, float w = 0) {
    ::ImGui::TableSetupColumn(tr::label(l).c_str(), flags, w);
}
inline bool BeginTabItem(const char* l, bool* open = nullptr, ImGuiTabItemFlags flags = 0) {
    return ::ImGui::BeginTabItem(tr::label(l).c_str(), open, flags);
}

// Popups are named by their title: every call with the name goes through the same label.
inline void OpenPopup(const char* name) { ::ImGui::OpenPopup(tr::label(name).c_str()); }
inline bool BeginPopupModal(const char* name, bool* open = nullptr, ImGuiWindowFlags flags = 0) {
    return ::ImGui::BeginPopupModal(tr::label(name).c_str(), open, flags);
}

}  // namespace dcp::ui

#define ImGui dcp::ui
