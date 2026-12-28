// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// farpoint_mano.h: las manos de la Quest y que mando se esta usando (fp-0.3). Lo incluye cadena.h, antes de cad_listen.
// Manda el ultimo mando que se toco (botones, gatillos o joysticks). Con los de la Quest, el arma va en la mano y solo vibran ellos; con el DualShock, el arma sigue a la vista y solo vibra el.
#pragma once
static cad_hand_pkt hd_s[2]; static volatile uint32_t hd_lk[2], hd_seq[2], hd_n, hd_bad; static volatile uint64_t hd_at[2], hd_quest, hd_ds; static uint32_t hd_swaps;
static bool hd_used(uint32_t buttons, const uint8_t *st, uint8_t l2, uint8_t r2)
{
    bool u = (buttons & CAD_M_BITS) || l2 > 40 || r2 > 40; for (int i = 0; i < 4; i++) { int v = st[i] - 128; u |= v > 45 || v < -45; } return u;
}
static volatile uint32_t hd_l2; static volatile uint64_t hd_l2t;      // gatillo frontal izquierdo de la Quest
static volatile uint32_t hd_r2q, hd_r2d;      // fp-0.12, para el registro: veces que se ha apretado R2 en la Quest y en el DualShock
static bool hd_squeeze(uint64_t t, bool was) { uint64_t at = __atomic_load_n(&hd_l2t, __ATOMIC_ACQUIRE); return at && hs_since(t, at) < 300000 && hd_l2 >= (was ? 70u : 130u); }
static bool hd_mine(void) { uint64_t q = __atomic_load_n(&hd_quest, __ATOMIC_RELAXED), d = __atomic_load_n(&hd_ds, __ATOMIC_RELAXED); return q && q >= d; }      // el ultimo usado es el de la Quest
static void hd_touch(volatile uint64_t *w, uint64_t t) { bool a = hd_mine(); __atomic_store_n(w, t, __ATOMIC_RELAXED); hd_swaps += a != hd_mine(); }
static void hd_take(const cad_hand_pkt *p, uint32_t ip, uint64_t t)
{
    float s = 0; const int h = p->on >> 1 & 1; bool ok = p->on < 4 && p->key == CAD_KEY && ip == cad_ip && cad_alive(t); for (int i = 0; i < 4; i++) s += p->q[i] * p->q[i];
    for (int i = 0; i < 3; i++) ok = ok && p->rel[i] > -2.f && p->rel[i] < 2.f;
    if (!ok || !(s > .98f && s < 1.02f)) { hd_bad++; return; }
    if (hd_at[h] && hs_since(t, hd_at[h]) < 1000000 && (int32_t)(p->seq - hd_seq[h]) <= 0) return;
    __atomic_add_fetch(&hd_lk[h], 1, __ATOMIC_SEQ_CST); hd_s[h] = *p; __atomic_add_fetch(&hd_lk[h], 1, __ATOMIC_SEQ_CST); hd_seq[h] = p->seq; hd_n++; __atomic_store_n(&hd_at[h], t, __ATOMIC_RELEASE);
}
static bool hd_get(uint64_t t, int h, float *q, float *rel)      // h: 0 derecha, 1 izquierda. false: no hay mano (sin app nueva, sin verse el mando, cortada o se usa el DualShock)
{
    uint64_t at = __atomic_load_n(&hd_at[h], __ATOMIC_ACQUIRE); if (!at || hs_since(t, at) > 300000 || !cad_alive(t) || !hd_mine()) return false;
    for (int i = 0; i < 100; i++) {
        uint32_t a = __atomic_load_n(&hd_lk[h], __ATOMIC_SEQ_CST); if (a & 1) continue;
        cad_hand_pkt p = hd_s[h]; __atomic_thread_fence(__ATOMIC_SEQ_CST); if (a != __atomic_load_n(&hd_lk[h], __ATOMIC_SEQ_CST)) continue;
        for (int k = 0; k < 4; k++) q[k] = p.q[k];
        for (int k = 0; k < 3; k++) rel[k] = p.rel[k];
        return p.on & 1;
    }
    return false;
}
