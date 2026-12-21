// Launcher translations (tools/launcher/i18n.h, i18n_table.h): every row is complete, can be drawn by the built-in font
// and keeps its printf conversions / "{}" gaps; composed texts and widget labels are translated as the launcher uses them.
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "../tools/launcher/i18n.h"

using namespace dcp;

static int g_fail = 0;
static void check(bool ok, const std::string& what) {
    if (!ok) std::printf("FAIL %s\n", what.c_str()), ++g_fail;
}
static void eq(const std::string& got, const std::string& want) { check(got == want, "got \"" + got + "\", want \"" + want + "\""); }

// The printf conversions of a format, in order ("%%" included: a lost one breaks the text).
static std::vector<std::string> conversions(const std::string& s) {
    std::vector<std::string> out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] != '%') continue;
        size_t e = i + 1;
        while (e < s.size() && std::string("0123456789.-+ l").find(s[e]) != std::string::npos) ++e;
        out.push_back(s.substr(i, e - i + 1));
        i = e;
    }
    return out;
}

static std::vector<std::string> gaps(const std::string& s) {
    std::vector<std::string> out;
    for (size_t i = 0; i < s.size(); ++i)
        if (s[i] == '{') out.push_back(s.substr(i, s.find('}', i) - i + 1));
    return out;
}

// Valid UTF-8 within U+0020..U+00FF (and newlines).
static bool latin1(const std::string& s) {
    for (size_t i = 0; i < s.size(); ++i) {
        const unsigned char c = (unsigned char)s[i];
        if (c == '\n' || (c >= 0x20 && c < 0x7f)) continue;
        if ((c != 0xC2 && c != 0xC3) || i + 1 >= s.size()) return false;
        const unsigned char d = (unsigned char)s[++i];
        if (d < 0x80 || d > 0xBF || (c == 0xC2 && d < 0xA0)) return false;
    }
    return true;
}

int main() {
    std::set<std::string> keys;
    for (const i18n::Row& r : i18n::kRows) {
        check(keys.insert(r.en).second, std::string("repeated key: ") + r.en);
        for (int l = 1; l < 5; ++l) {
            const char* t = i18n::column(r, l);
            if (!t || !*t) { check(false, std::string("missing translation: ") + r.en); continue; }
            check(latin1(t), std::string("not Latin-1: ") + t);
            check(std::string(t).find("##") == std::string::npos, std::string("## in: ") + t);
            if (i18n::is_pattern(r.en)) check(gaps(r.en) == gaps(t), std::string("gaps differ: ") + t);
            else check(conversions(r.en) == conversions(t), std::string("conversions differ: ") + t);
        }
    }
    // Text already translated may pass through a second lookup (CalcTextSize): it must stay the same.
    for (int l = 1; l < 5; ++l) {
        i18n::current() = l;
        for (const i18n::Row& r : i18n::kRows) {
            const char* t = i18n::column(r, l);
            const char* again = i18n::find(t);
            check(!again || std::string(again) == t, std::string("translated twice: ") + t);
        }
    }

    i18n::set_language("en");
    eq(i18n::text("Ready to play."), "Ready to play.");
    eq(i18n::label("Browse##install"), "Browse###Browse##install");
    i18n::set_language("xx");  // unknown: English
    eq(i18n::format("Close"), "Close");

    // First start: the first of the system's preferred languages the launcher has, else English.
    eq(i18n::first_start({"es", "en"}), "es");
    eq(i18n::first_start({"ca", "ES", "en"}), "es");  // Catalan first: Spanish next (case ignored)
    eq(i18n::first_start({"ja", "en", "fr"}), "en");  // English counts: it comes before French
    eq(i18n::first_start({"pt", "ru"}), "en");
    eq(i18n::first_start({}), "en");  // the system gave no list

    i18n::set_language("es");
    eq(i18n::text("Ready to play."), "Listo para jugar.");
    eq(i18n::text("/Users/someone/Game"), "/Users/someone/Game");
    eq(i18n::text("Up to date (v1.4-mac.2)"), "Al día (v1.4-mac.2)");
    eq(i18n::text("DRACRO.CPK missing (game data)"), "Falta DRACRO.CPK (datos del juego)");
    eq(i18n::text("DRACRO.CPK is incomplete (1.00 of 5.26 GB): copy it again"), "DRACRO.CPK está incompleto (1.00 of 5.26 GB): cópialo otra vez");
    eq(i18n::text("Step 2 of 3: recompiling your game (first run only)"), "Paso 2 de 3: recompilando el juego (solo la primera vez)");
    eq(i18n::text("Step 1 of 3: preparing the recompiler (3/40)"), "Paso 1 de 3: preparando el recompilador (3/40)");
    eq(i18n::text("sce_module/libc.prx is still encrypted: dump it again, decrypted (or delete it)"),
       "sce_module/libc.prx sigue cifrado: vuelve a volcarlo, descifrado (o bórralo)");
    eq(i18n::text("<- Cross"), "<- Equis");
    eq(i18n::text("You and Home are now friends."), "Tú y Home ya sois amigos.");  // a player's name stays
    // Labels: the spaces stay, and what ImGui hashes as the id (from "###" on) is the same in every language.
    for (const i18n::Row& r : i18n::kRows) {
        if (i18n::is_pattern(r.en)) continue;
        for (const char* suffix : {"", "##id"}) {
            std::set<std::string> ids;
            for (int l = 0; l < 5; ++l) {
                i18n::current() = l;
                const std::string s = i18n::label(std::string(r.en) + suffix);
                const size_t at = s.find("###");
                ids.insert(at == std::string::npos ? s : s.substr(at));
            }
            check(ids.size() == 1, std::string("id changes with the language: ") + r.en);
        }
    }
    i18n::set_language("es");
    eq(i18n::label("   Update##update"), "   Actualizar###   Update##update");
    eq(i18n::label("##language"), "##language");
    eq(i18n::label("720p"), "720p");
    std::printf(g_fail ? "%d FAILED\n" : "ok\n", g_fail);
    return g_fail != 0;
}
