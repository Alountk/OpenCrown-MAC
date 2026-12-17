// Per-gamepad button remap: pad ids, the file format, defaults. No SDL.
#include <cstdio>
#include <string>

#include "../tools/common/pad_remap.h"

using namespace dcp::padremap;

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); ++failures; } } while (0)

int main() {
    // Ids: the pad's own serial when it has one, else model + order among pads of that model.
    CHECK(pad_id("A4-AE-11-7F-1F-F6", 0x54c, 0x9cc, 1) == "serial:a4-ae-11-7f-1f-f6");
    CHECK(pad_id("A4-AE-11-7F-1F-F6", 0x54c, 0x9cc, 2) == "serial:a4-ae-11-7f-1f-f6");
    CHECK(pad_id("", 0x45e, 0x2e0, 1) == "model:045e:02e0#1");
    CHECK(pad_id("", 0x45e, 0x2e0, 2) == "model:045e:02e0#2");

    // No remap saved: every button is itself.
    Store s;
    for (int b = 0; b < kBtnCount; ++b) CHECK(s.get("serial:x")[b] == b);

    // Swap Cross and Circle on one pad; another pad is untouched.
    s.set("serial:x", Cross, src_index("east"));
    s.set("serial:x", Circle, src_index("south"));
    CHECK(s.get("serial:x")[Cross] == src_index("east"));
    CHECK(s.get("serial:x")[Circle] == src_index("south"));
    CHECK(s.get("serial:y")[Cross] == Cross);

    // Round trip through the file text.
    Store t = parse(to_text(s));
    CHECK(t.get("serial:x") == s.get("serial:x"));
    CHECK(t.get("serial:y")[Cross] == Cross);

    // A pad whose map is back to the default is not written.
    s.reset("serial:x");
    CHECK(to_text(s).find("serial:x") == std::string::npos);
    CHECK(s.get("serial:x")[Cross] == Cross);

    // Hand-edited file: comments, blank lines, unknown names and lines before any [pad] are ignored; names are case-insensitive.
    Store u = parse("cross = north\n# c\n\n[model:045e:02e0#1]\nSquare = NORTH\nbogus = south\ncircle = nowhere\nl1 = leftshoulder\nnonsense\n");
    CHECK(u.get("model:045e:02e0#1")[Square] == src_index("north"));
    CHECK(u.get("model:045e:02e0#1")[Circle] == Circle);
    CHECK(u.get("model:045e:02e0#1")[L1] == L1);
    CHECK(u.get("").size() == size_t(kBtnCount) && u.get("")[Cross] == Cross);
    CHECK(btn_index("Cross") == Cross && btn_index("nope") == -1 && src_index("") == -1);

    if (failures == 0) std::puts("pad_remap: all tests passed");
    return failures ? 1 : 0;
}
