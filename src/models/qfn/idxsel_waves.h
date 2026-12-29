// [q35-idxsel-w] Wave plan for the segmented index selection (launch sites in src/models/qfn/step_layer.cuh and
// src/models/qfn/step_rows.cuh; included at the top of engine.cu and of step_rows.cuh): k_idx_select_seg runs in
// waves of at most wseg segment blocks (the single-launch residency cap isel_cap_ divided by the row multiplier),
// each wave starting where the previous ended; the kernel takes the wave's first segment through its s0 argument
// (kernels/attention_indexer.cuh k_idx_select_seg). Extracted as a rule so tests/idxsel_waves_unit.cpp can pin the
// coverage contract (every segment launched exactly once, waves within the residency cap) without a GPU. Port of
// Omega's src/flash/idxsel_waves.h (b3c4268, 2.0.0 era) to the 2.7.x layout; rule body unchanged.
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