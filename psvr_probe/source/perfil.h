// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// perfil.h: que juegos se admiten y con que valores (v1.37). Un juego que no este aqui, o que este en otra version, se deja como si el plugin no existiera.
// La version se reconoce por el tamano de las tres partes de su programa: es lo que se ha visto igual en todas las pruebas (T4d a T5d).
// Los valores de Squadrons son los que ya se usaban; pasarlos aqui no cambia su comportamiento.
#pragma once
#include <stdint.h>
typedef struct {
    const char *title, *name; uint32_t kb[3];
    int32_t rate_lo, rate_hi, steady_s;                 // ritmo de consultas del visor en su menu principal, y cuantos segundos seguidos
    uint64_t wait_us, latest_us, fake_us;               // espera en el menu; si pasado este tiempo no ha empezado, no se finge; la VR no tiene tope de tiempo (v1.37)
} pf_game;
static const pf_game pf_list[] = {
#ifdef FARPOINT // medidas confirmadas en la consola (FP_obs1, 27-12-2026). Pide el visor a los 6 s de arrancar: la VR empieza ahi, no por el ritmo.
    { "CUSA04508", "Farpoint", { 70272, 5232, 2720 }, 20, 130, 5, 10000000ull, 3600000000ull, 1ull << 62 },
#elif defined AC7      // plugin aparte, con su carpeta: aqui Squadrons no esta. Medidas y ritmo: AC7_obs1 (26-12-2026)
    { "CUSA07202", "Ace Combat 7", { 79984, 9936, 7504 }, 50, 70, 5, 10000000ull, 3600000000ull, 1ull << 62 },
#else
    { "CUSA15089", "Star Wars: Squadrons", { 72944, 10448, 5328 }, 50, 70, 5, 60000000ull, 600000000ull, 1ull << 62 },
#endif
};
static const pf_game *pf = &pf_list[0];
enum { PF_OK, PF_TITLE, PF_VERSION };
#ifdef FARPOINT
#define PF_SAME(a, b) ((a) <= (b) + 16 && (b) <= (a) + 16)
#else
#define PF_SAME(a, b) ((a) == (b))
#endif
static __attribute__((unused)) int pf_check(const char *title, const uint32_t *kb, uint32_t n)
{
    int r = PF_TITLE;
    for (uint32_t i = 0; i < sizeof pf_list / sizeof *pf_list; i++) {
        const char *a = pf_list[i].title, *b = title; while (*a && *a == *b) { a++; b++; }
        if (*a || *b) continue;
        r = PF_VERSION; if (n == 3 && PF_SAME(kb[0], pf_list[i].kb[0]) && PF_SAME(kb[1], pf_list[i].kb[1]) && PF_SAME(kb[2], pf_list[i].kb[2])) { pf = &pf_list[i]; return PF_OK; }
    }
    return r;
}
