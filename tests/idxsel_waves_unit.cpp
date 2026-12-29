// CPU unit test of the idxsel wave plan (src/models/qfn/idxsel_waves.h). Registered in ctest's required lane by
// CMakeLists.txt (the 2.7.x Docker test stage excludes test_env.py, so ctest is the registration point).
// Contract: every segment of [0, iseg) is launched exactly once (the kernel maps block b of a wave to start + b),
// no wave exceeds the residency-cap width wseg, waves tile in ascending order, and an empty selection launches
// nothing. Boundary shapes: iseg around the 2048 boundary (a full resident launch width) and widths below/above it.
#include "models/qfn/idxsel_waves.h"

#include <cstdio>
#include <vector>

static int fails = 0;
#define EXPECT(c)                                                                          \
    do {                                                                                   \
        if (!(c)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } \
    } while (0)

int main() {
    const int isegs[] = {0, 1, 7, 2047, 2048, 2049, 4096, 4097, 5000};
    const int wsegs[] = {1, 2, 1024, 2047, 2048, 4096, 100000, 0, -5};
    for (int iseg : isegs) {
        for (int wseg : wsegs) {
            auto v = qe_idxsel::waves(iseg, wseg);
            const int w = wseg < 1 ? 1 : wseg;
            EXPECT((int)v.size() == (iseg + w - 1) / w);
            std::vector<char> seen(iseg, 0);
            int prev_end = 0;
            int total = 0;
            for (const auto& wv : v) {
                EXPECT(wv.blocks > 0 && wv.blocks <= w);
                EXPECT(wv.start == prev_end);  // tiling, ascending, no gaps
                for (int b = 0; b < wv.blocks; b++) {
                    const int s = wv.start + b;  // the kernel's s = s0 + blockIdx.x
                    EXPECT(s >= 0 && s < iseg && !seen[s]);
                    seen[s] = 1;
                }
                prev_end = wv.start + wv.blocks;
                total += wv.blocks;
            }
            EXPECT(total == iseg);
            EXPECT(prev_end == iseg);
        }
    }
    if (fails) { fprintf(stderr, "idxsel_waves_unit: %d FAILURES\n", fails); return 1; }
    (void)fprintf(stdout, "idxsel_waves_unit OK\n");
    return 0;
}