// CPU unit test of the KV-auto rule (src/flash/kv_auto_rule.h). Built and run by tests/test_env.py.
// Table: TP always sizes from leftover VRAM; one card only above 24 GiB (the 4090D's ~24.6 GiB is in, a full
// 24.0 GiB card out); reserve defaults 8192 MB single card, 4096 MB TP.
#include "flash/kv_auto_rule.h"

#include <cstdio>

static int fails = 0;
#define EXPECT(c)                                                                          \
    do {                                                                                   \
        if (!(c)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } \
    } while (0)

static const long long GiB = 1LL << 30;

int main() {
    using namespace qe_kvauto;
    // one card: nothing below or at the 24 GiB line, everything above it
    EXPECT(!applies(1, 16 * GiB));
    EXPECT(!applies(1, 23 * GiB + 1));
    EXPECT(!applies(1, 24 * GiB));            // (24.0 GiB exactly: still no spare)
    EXPECT(applies(1, 24 * GiB + 1));
    EXPECT(applies(1, 26 * GiB));             // (the 4090D class: above the line)
    EXPECT(applies(1, 32 * GiB));
    EXPECT(applies(1, 48 * GiB));             // (A6000: where the old clamp cost ~half the pool)
    EXPECT(applies(1, 128 * GiB));
    // TP: the rule never consults totalGlobalMem
    EXPECT(applies(2, 8 * GiB));
    EXPECT(applies(2, 0));
    EXPECT(applies(4, 24 * GiB));
    // reserve defaults (FLASH_KV_AUTO_RESERVE_MB overrides live in flash.cu, not in the rule)
    EXPECT(reserve_mb_default(1) == 8192.0);
    EXPECT(reserve_mb_default(2) == 4096.0);
    EXPECT(reserve_mb_default(8) == 4096.0);
    if (fails) { fprintf(stderr, "kv_auto_rule_unit: %d FAILURES\n", fails); return 1; }
    (void)fprintf(stdout, "kv_auto_rule_unit OK\n");
    return 0;
}
