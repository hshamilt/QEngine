// [q35-ngram-pin] Registration units of a pinned host buffer (call sites in src/flash/flash.cu: pin_host_file,
// pin_host_memfd, pin_host): `whole` gives the boundaries (offsets from the returned pointer: first 0, last n) of
// sub-ranges that a kernel reads linearly from their own device pointer (the n-gram table's shards). On a device
// whose registered-memory alias is not the host pointer (`uva` false: cudaDevAttrCanUseHostPointerForRegisteredMem
// == 0, WSL) each tile becomes one registration, because separate registrations' device aliases are not contiguous
// there and a base + row * stride read that leaves its registration reads other memory; with true UVA (native
// Linux) the alias is the host address and the page-aligned chunked registration stays. Extracted as a rule so
// tests/pin_segments_unit.cpp can pin the segmentation contract without a GPU.
#pragma once

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

namespace qe_pinseg {

inline std::vector<std::pair<size_t, size_t>> segments(size_t n, size_t cap, size_t lead,
                                                       const std::vector<size_t>* whole,
                                                       int threads, bool one_range, bool uva) {
    std::vector<std::pair<size_t, size_t>> s;
    if (one_range) {
        s.push_back({0, cap});
        return s;
    }
    bool tiles = whole && whole->size() >= 2 && whole->front() == 0 && whole->back() == n;
    for (size_t i = 1; tiles && i < whole->size(); i++) tiles = (*whole)[i] > (*whole)[i - 1];
    if (tiles && !uva) {
        for (size_t i = 0; i + 1 < whole->size(); i++) s.push_back({lead + (*whole)[i], lead + (*whole)[i + 1]});
        return s;
    }
    threads = std::max(1, threads);
    const size_t PG = (size_t)2 << 20;
    const size_t nt = std::max<size_t>(1, std::min<size_t>((size_t)threads, std::max<size_t>(1, cap / PG)));
    for (size_t t = 0; t < nt; t++) {
        const size_t a = cap / PG * t / nt * PG;
        const size_t b = t + 1 == nt ? cap : cap / PG * (t + 1) / nt * PG;  // (the last chunk ends at cap, which pin_host_memfd does not 2 MB-round)
        s.push_back({a, b});
    }
    return s;
}

}  // namespace qe_pinseg
