// [q35-kvauto] Which configurations size the KV pool from the VRAM left after full expert residency
// (src/flash/flash.cu Worker::alloc_state): TP on 2+ cards, or one card with more than 24 GiB of VRAM (a 24 GiB card
// has nothing to spare: one context's pool is all its experts leave). Reserve defaults: 4096 MB for TP; 8192 MB for
// one card (4096 left only 0.43 GiB free and 0.8 GB of expert groups host-backed at max-ctx 1M; 8192 keeps every
// group resident with ~3.8 GiB free for the prefill workspace). Extracted as a rule so tests/kv_auto_rule_unit.cpp
// can pin the table without a GPU. FLASH_KV_AUTO=0 still switches the whole path off in flash.cu.
#pragma once

namespace qe_kvauto {

inline bool applies(int ngpu, long long total_global_mem_bytes) {
    return ngpu >= 2 || total_global_mem_bytes > (24LL << 30);
}

inline double reserve_mb_default(int ngpu) { return ngpu >= 2 ? 4096.0 : 8192.0; }

}  // namespace qe_kvauto
