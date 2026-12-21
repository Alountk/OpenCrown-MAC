// Launcher text in the language of the Game page's selector (en / fr / es / de / it, the same setting the game gets).
// macOS only: elsewhere nothing calls set_language and the launcher stays in English, as upstream's.
// The launcher's code keeps its English literals: they are the keys of i18n_table.h, looked up when the text is drawn.
// Whatever has no translation (paths, player names, low-level errors) is shown as it is.
#pragma once

#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

namespace dcp::i18n {

// A row: the English text and its translations. Keys used as printf formats keep the same conversions in the same order.
// "{}" in a key stands for any text, copied as it is into the translation's "{}" (same order); "{t}" is translated too.
struct Row {
    const char *en, *fr, *es, *de, *it;
};

inline constexpr Row kRows[] = {
#include "i18n_table.h"
};

inline int& current() {  // 0 = English, then Row's order
    static int lang = 0;
    return lang;
}

inline constexpr const char* kIds[] = {"en", "fr", "es", "de", "it"};  // launcher.ini `language`, in Row's order

inline void set_language(const std::string& id) {
    current() = 0;
    for (int i = 0; i < 5; ++i)
        if (id == kIds[i]) current() = i;
}

// The language of a first start (no launcher.ini yet): the first of the system's preferred languages, most preferred
// first, that the launcher has; English when none is.
inline std::string first_start(const std::vector<std::string>& preferred) {
    for (std::string l : preferred) {
        for (char& c : l) c = char(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
        for (const char* id : kIds)
            if (l == id) return id;
    }
    return "en";
}

inline const char* column(const Row& r, int lang) {
    const char* const c[] = {r.en, r.fr, r.es, r.de, r.it};
    return c[lang];
}

inline bool is_pattern(const char* s) { return std::strstr(s, "{}") || std::strstr(s, "{t}"); }

// The row of a whole text, nullptr when there is none.
inline const Row* row(const std::string& en) {
    static const auto index = [] {
        std::unordered_map<std::string, const Row*> m;
        for (const Row& r : kRows)
            if (!is_pattern(r.en)) m.emplace(r.en, &r);
        return m;
    }();
    const auto it = index.find(en);
    return it == index.end() ? nullptr : it->second;
}

// The translation of a whole text; nullptr when there is none (or the language is English).
inline const char* find(const std::string& en) {
    if (current() == 0) return nullptr;
    const Row* r = row(en);
    return r ? column(*r, current()) : nullptr;
}

// Splits "Step {} of {}: {t}" into its literal parts; `nested` tells which gaps are "{t}".
inline std::vector<std::string> split(const std::string& p, std::vector<bool>* nested) {
    std::vector<std::string> lit(1);
    for (size_t i = 0; i < p.size();) {
        const bool plain = p.compare(i, 2, "{}") == 0, t = p.compare(i, 3, "{t}") == 0;
        if (plain || t) {
            lit.emplace_back();
            if (nested) nested->push_back(t);
            i += plain ? 2 : 3;
        } else lit.back() += p[i++];
    }
    return lit;
}

// A text to show, maybe composed at run time: the whole text, else the first pattern it fits, else as it is.
inline std::string text(const std::string& en) {
    if (current() == 0) return en;
    if (const char* t = find(en)) return t;
    for (const Row& r : kRows) {
        if (!is_pattern(r.en)) continue;
        std::vector<bool> nested;
        const std::vector<std::string> lit = split(r.en, &nested);
        if (en.compare(0, lit[0].size(), lit[0]) != 0) continue;
        std::vector<std::string> got;
        size_t pos = lit[0].size();
        bool ok = true;
        for (size_t k = 1; ok && k < lit.size(); ++k) {
            size_t at;
            if (k + 1 < lit.size()) at = en.find(lit[k], pos);
            else {  // the last part is the end of the text
                at = en.size() >= pos + lit[k].size() ? en.size() - lit[k].size() : std::string::npos;
                if (at != std::string::npos && en.compare(at, lit[k].size(), lit[k]) != 0) at = std::string::npos;
            }
            if (at == std::string::npos) ok = false;
            else got.push_back(en.substr(pos, at - pos)), pos = at + lit[k].size();
        }
        if (!ok) continue;
        const std::vector<std::string> out = split(column(r, current()), nullptr);
        std::string s = out[0];
        for (size_t k = 1; k < out.size(); ++k) s += (nested[k - 1] ? text(got[k - 1]) : got[k - 1]) + out[k];
        return s;
    }
    return en;
}

// A widget label: leading spaces and the "##id" part are kept apart from the text. "Text###<English label>" gives the
// widget the same ImGui id in every language, English included (ImGui hashes the "###" too).
inline std::string label(const std::string& en) {
    const size_t b = en.find_first_not_of(' '), e = en.find("##");
    if (b == std::string::npos || b == e) return en;
    const Row* r = row(en.substr(b, e == std::string::npos ? e : e - b));
    return r ? en.substr(0, b) + column(*r, current()) + "###" + en : en;
}

// A printf format.
inline const char* format(const char* en) {
    const char* t = find(en);
    return t ? t : en;
}

}  // namespace dcp::i18n
