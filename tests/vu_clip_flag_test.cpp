#include "ps2/vu_ops.hpp"

#include <cstdio>

// The clip flag FCGET reads is the one written last in time. FCSET takes effect at once,
// while a CLIP lands four cycles after it issues, so a CLIP issued before an FCSET can land
// after it (Guitar Hero II's clipper: CLIP, CLIP, ..., FCSET 0, FCGET).
int main() {
    using namespace ps2;
    using namespace ps2::vuops;
    int failures = 0;
    const auto check = [&](bool ok, const char *message) {
        if (!ok) { std::fprintf(stderr, "FAIL: %s\n", message); ++failures; }
    };
    Vu0Regs r{};
    FlagPipe fl;
    fl.start(r);
    const auto step = [&] { ++fl.t; };
    step(); r.clip = 0; fl.set_clip(r.clip, fl.now() - 4u);  // FCSET 0
    step(); step(); step();
    step(); r.clip = (r.clip << 6 | 0x01u) & 0xFFFFFFu; fl.set_clip(r.clip, fl.now());  // CLIP, +x out
    step(); r.clip = (r.clip << 6 | 0x01u) & 0xFFFFFFu; fl.set_clip(r.clip, fl.now());  // CLIP
    step(); step();
    step(); r.clip = 0; fl.set_clip(r.clip, fl.now() - 4u);  // FCSET 0, three cycles after the second CLIP
    step();
    check((fl.clip() & 0xFFFu) == 0x041u, "FCGET one cycle after FCSET reads the CLIP pair landing then");
    step(); step(); step(); step();
    check(fl.clip() == 0x041u, "later reads still see the last CLIP, written after the FCSET");
    step(); r.clip = 0x123u; fl.set_clip(r.clip, fl.now() - 4u);  // FCSET with nothing in flight
    check(fl.clip() == 0x123u, "FCSET is visible at once");
    step(); r.clip = (r.clip << 6 | 0x02u) & 0xFFFFFFu; fl.set_clip(r.clip, fl.now());
    step(); step(); step();
    check(fl.clip() == 0x123u, "a CLIP is not visible for three cycles");
    step();
    check(fl.clip() == ((0x123u << 6) | 0x02u), "a CLIP is visible four cycles after it issues");
    if (failures) return 1;
    std::puts("VU clip flag ordering PASS");
    return 0;
}
