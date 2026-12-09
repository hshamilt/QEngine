// [q35-idxsel-w] Wave plan for the segmented index selection (Worker launch sites in src/flash/flash.cu and
// src/flash/flash_batch.cuh): k_idx_select_seg runs in waves of at most wseg segment blocks (the single-launch
// residency cap isel_cap_ divided by the row multiplier), each wave starting where the previous ended; the kernel
// maps block b of a wave to segment start + b (flash_kernels.cuh: s = s0 + blockIdx.x). Extracted as a rule so
// tests/idxsel_waves_unit.cpp can pin the coverage contract (every segment launched exactly once, waves within the
// residency cap) without a GPU.
#pragma once

#include <vector>

namespace qe_idxsel {

struct Wave {
    int start;   // first segment index of the wave (kernel argument s0)
    int blocks;  // segment blocks of the wave (launch grid.x)
};

// waves of wseg over [0, iseg); wseg < 1 clamps to 1 (a 0 cap would otherwise spin forever)
inline std::vector<Wave> waves(int iseg, int wseg) {
    std::vector<Wave> v;
    if (wseg < 1) wseg = 1;
    for (int s0 = 0; s0 < iseg; s0 += wseg) v.push_back({s0, wseg < iseg - s0 ? wseg : iseg - s0});
    return v;
}

}  // namespace qe_idxsel
