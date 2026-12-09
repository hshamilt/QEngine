// CPU unit test of the n-gram pin registration units (src/flash/pin_segments.h). Built and run by tests/test_env.py.
// Contract: one_range registers cap as a single segment; on a non-UVA device valid `whole` tile boundaries become
// one registration per tile (offsets from the returned pointer, so lead is added), while true UVA or malformed tiles
// fall back to page-aligned chunks that tile [0, cap) exactly, never exceeding the thread clamp. Boundary shapes:
// caps below/around the 2 MiB registration granularity, thread counts at/below the clamp, tile sets with a bad
// front/back/duplicate.
#include "flash/pin_segments.h"

#include <cstdio>
#include <vector>

static int fails = 0;
#define EXPECT(c)                                                                          \
    do {                                                                                   \
        if (!(c)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } \
    } while (0)

static const size_t PG = (size_t)2 << 20;

// The chunked fallback must tile [0, cap) exactly: ascending, no gaps or overlaps, every interior boundary a
// multiple of the registration granularity, the last ending at cap, and the segment count at the thread clamp.
static void expect_chunk_tiling(const std::vector<std::pair<size_t, size_t>>& s, size_t cap, int threads) {
    const size_t nt = std::max<size_t>(1, std::min<size_t>((size_t)std::max(1, threads), std::max<size_t>(1, cap / PG)));
    EXPECT(s.size() == nt);
    for (size_t i = 0; i < s.size(); i++) {
        EXPECT(s[i].second > s[i].first);
        if (i == 0) {
            EXPECT(s[i].first == 0);
        } else {
            EXPECT(s[i].first == s[i - 1].second);                       // ascending tiling, no gaps
            EXPECT(s[i].first % PG == 0);                                 // chunk starts are granularity-aligned
        }
    }
    EXPECT(!s.empty() && s.back().second == cap);
}

int main() {
    // one_range: cap as it is, whatever the tiles or thread count say.
    {
        std::vector<size_t> whole = {0, 3, 6};
        for (size_t cap : {(size_t)1, PG, 5 * PG}) {
            auto s = qe_pinseg::segments(6, cap, 4096, &whole, 32, true, false);
            EXPECT(s.size() == 1 && s[0].first == 0 && s[0].second == cap);
        }
    }
    // Valid tiles on a non-UVA device: one registration per tile, offsets from the returned pointer.
    {
        std::vector<size_t> whole = {0, 1, 3, 6};
        auto s = qe_pinseg::segments(6, 8 * PG, 4096, &whole, 32, false, false);
        EXPECT(s.size() == 3);
        if (s.size() == 3) {
            EXPECT(s[0].first == 4096 && s[0].second == 4097);
            EXPECT(s[1].first == 4097 && s[1].second == 4099);
            EXPECT(s[2].first == 4099 && s[2].second == 4102);
        }
        // 128-shard shape: contiguous tiles cover [lead, lead + n) exactly.
        const size_t k = 1 << 20, n = 128 * k;
        std::vector<size_t> shards(129);
        for (size_t i = 0; i <= 128; i++) shards[i] = i * k;
        auto t = qe_pinseg::segments(n, 130 * k, 8192, &shards, 32, false, false);
        EXPECT(t.size() == 128);
        size_t covered = 0;
        for (const auto& seg : t) {
            EXPECT(seg.first == 8192 + covered && seg.second - seg.first == k);
            covered += seg.second - seg.first;
        }
        EXPECT(covered == n);
    }
    // True UVA keeps the chunked registration even with valid tiles.
    {
        std::vector<size_t> whole = {0, 1, 3, 6};
        auto s = qe_pinseg::segments(6, 5 * PG, 0, &whole, 4, false, true);
        EXPECT(s.size() == 4);
        if (s.size() == 4) {  // exact: nt = min(4, cap/PG = 5) = 4 over 5 granules
            EXPECT(s[0].first == 0 && s[0].second == PG);
            EXPECT(s[1].first == PG && s[1].second == 2 * PG);
            EXPECT(s[2].first == 2 * PG && s[2].second == 3 * PG);
            EXPECT(s[3].first == 3 * PG && s[3].second == 5 * PG);
        }
        expect_chunk_tiling(s, 5 * PG, 4);
    }
    // Malformed tile sets fall back to chunks even on a non-UVA device.
    {
        const std::vector<std::vector<size_t>> bad = {
            {}, {0}, {1, 3, 6}, {0, 2, 5}, {0, 4, 4, 6}, {0, 6, 3},
        };
        for (const auto& whole : bad) {
            const std::vector<size_t>* p = whole.empty() ? nullptr : &whole;
            auto s = qe_pinseg::segments(6, 3 * PG, 0, p, 8, false, false);
            expect_chunk_tiling(s, 3 * PG, 8);
        }
    }
    // Chunk arithmetic: caps below and above the granularity, thread counts at/below the clamp.
    for (size_t cap : {PG / 2, PG, PG + 1, 5 * PG, 5 * PG + 4096}) {
        for (int threads : {-5, 0, 1, 2, 4, 64}) {
            auto s = qe_pinseg::segments(1 << 20, cap, 0, nullptr, threads, false, false);
            expect_chunk_tiling(s, cap, threads);
        }
    }
    if (fails) { fprintf(stderr, "pin_segments_unit: %d FAILURES\n", fails); return 1; }
    (void)fprintf(stdout, "pin_segments_unit OK\n");
    return 0;
}
