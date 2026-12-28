// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// fakeplan.h: decide CUANDO se finge el visor (v1.25). Sin llamadas a la consola.
//
// spoof=0 -> no hace nada, nunca.
// spoof=1 -> 1. espera a que el juego consulte a ritmo de menu (50-70/s) 5 s seguidos
//            2. cuenta 60 s; si el ritmo se sale 2 s seguidos (una carga), reinicia
//            3. avisa con una notificacion y espera 3 s
//            4. finge hasta completar los tramos de VR, unos 52 s (90 s como mucho) o hasta que salte un tope, y vuelve a la real
// Una sola vez por arranque, y una sola vez por autorizacion (archivo spoof_usado_v125.txt,
// que crea fp.prepare antes de fingir y que el plugin nunca borra).
#pragma once
#include "hookslots.h"
#include "perfil.h"
#include "seguro.h"
#include "textos.h"

#define FP_STEADY_S    5
#define FP_WAIT_US     60000000ull
#define FP_WARN_US     3000000ull
#ifdef PARTIDA
#undef  FP_STEADY_S
#undef  FP_WAIT_US
#define FP_STEADY_S    pf->steady_s
#define FP_WAIT_US     pf->wait_us
#define FP_FAKE_US     pf->fake_us    // sin tope: acaba al pedirlo desde la Quest, con 30 minutos sin su senal, al cerrar el juego o por un fallo
#define FP_LATEST_US   pf->latest_us
#elif defined CADENA
#define FP_FAKE_US     240000000ull   // tope; lo normal es acabar a los 184 s de imagenes reales
#define FP_LATEST_US   600000000ull   // hay que ponerse la Quest y abrir su app
#else
#define FP_FAKE_US     90000000ull    // tope; lo normal es acabar a los 52 s de imagenes reales
#define FP_LATEST_US   190000000ull   // si a estas alturas no ha empezado, no se finge
#endif

typedef enum { FP_OFF, FP_STEADY, FP_COUNT, FP_WARN, FP_FAKE, FP_DONE, FP_ABORT } fp_state;
typedef struct {
    void (*notify)(const char *text);
    bool (*memory)(void);             // reserva la memoria de la medida (md_buf)
    bool (*prepare)(uint32_t *user);  // crea el archivo de intento usado y averigua el usuario
} fp_api;

// Copia el aviso; sin acentos si se pidio: UTF-8 de dos bytes (y "…", de tres) a letras sencillas.
static __attribute__((unused)) void tx_copy(char *o, size_t cap, const char *s, bool plain)
{
    static const char *const A = "\x81\x89\x8d\x93\x9a\x91\xa1\xa9\xad\xb3\xba\xb1", *const B = "AEIOUNaeioun"; size_t n = 0;
    while (*s && n + 4 < cap) {
        if (plain && (uint8_t)*s == 0xc3 && s[1]) { char c = '?'; for (int i = 0; A[i]; i++) if (A[i] == s[1]) c = B[i]; o[n++] = c; s += 2; }
        else if (plain && (uint8_t)*s == 0xc2 && s[1]) s += 2;
        else if (plain && (uint8_t)*s == 0xe2 && s[1] && s[2]) { o[n++] = '.'; o[n++] = '.'; o[n++] = '.'; s += 3; }
        else o[n++] = *s++;
    }
    o[n] = 0;
}
#define fp_alive cad_alive
static fp_api   fp;
static fp_state fp_st = FP_OFF;
static uint64_t fp_start, fp_t;
static int      fp_good, fp_bad;

static void fp_log(const char *s) { mw_line(hs.now_us()); mw_s(s); mw_c('\n'); mw_flush(); }
static void fp_init(bool spoof) { fp_start = hs.now_us(); fp_st = spoof ? FP_STEADY : FP_OFF;
#ifdef FARPOINT
    fp_waits = spoof;
#endif
}
#ifdef PARTIDA
static void fp_tell(const char *s) { if (fp_alive(hs.now_us())) fp.notify(s); }      // sin la app abierta no se molesta con avisos
// La Quest aparece, se pierde o vuelve: un aviso por cambio. "Sin senal", a los 4 s de silencio y no mas de una vez cada 30 s; "reconectada", solo si se dijo lo otro.
static void fp_quest(uint64_t t)
{
    static int st; static bool shown; static uint64_t said; static uint32_t ok_n;      // st: 0 aun no ha venido, 1 esperandola, 2 conectada, 3 sin senal
    if (fp_st != FP_STEADY && fp_st != FP_COUNT && fp_st != FP_WARN && fp_st != FP_FAKE) return;
    uint64_t gap = cad_rx_at ? hs_since(t, cad_rx_at) : ~0ull; bool on = gap < 1500000;
    if (st < 2) {
        if (on) { st = 2; fp_log("AVISO: Quest conectada"); fp.notify(TX_CONN); }
        else if (!st && t - fp_start > 8000000) { st = 1; fp_log("AVISO: esperando a la Quest"); fp.notify(TX_READY); }
    } else if (st == 2 && gap > 4000000) { st = 3; ok_n = 0; shown = !said || t - said > 30000000; fp_log("AVISO: Quest sin senal"); if (shown) { said = t; fp.notify(TX_LOST); } }
    else if (st == 3) { ok_n = on ? ok_n + 1 : 0; if (ok_n >= 2) { st = 2; fp_log("AVISO: Quest reconectada"); if (shown) fp.notify(TX_BACK); } }
}
// Lo que se le cuenta a la Quest y la marca del seguro.
static void fp_report(uint64_t t)
{
    static bool ready, over; static uint64_t ended; uint32_t c = CS_NONE;
    if (!ready && fp_st != FP_OFF && fp_st != FP_STEADY && fp_st != FP_ABORT) { ready = true; if (sg_phase == 'A' || sg_phase == 'D') sg_go('B'); }      // menu estable: el arranque fue bien
#ifdef FARPOINT
    if (!ready && fp_st == FP_STEADY && dl_ask) { ready = true; if (sg_phase == 'A' || sg_phase == 'D') sg_go('B'); }      // ya pidio el visor: arranco bien, aunque aqui se cierre el juego
#endif
    if (fp_st == FP_ABORT && !over && !hs_fake_ever) { over = true; sg_go('B'); }
    if (fp_st == FP_DONE) { if (!ended) ended = t; if (!over && t - ended > 5000000) { over = true; sg_go('B'); } }                                     // 5 s de margen: salir de la VR tambien podria fallar
    sg_tick(__atomic_load_n(&pm_ps, __ATOMIC_ACQUIRE) != 0);
#ifdef FARPOINT
    iz_service(sg_now);
#endif
    if (fp_st == FP_FAKE) {
        cad_vr_s = vr_real_first ? (uint32_t)(hs_since(t, vr_real_first) / 1000000) : 0;
    } else cad_vr_s = 0;
    cad_wait_s = 0;
    switch (fp_st) {
    case FP_STEADY: c = CS_MENU; break;
    case FP_COUNT: c = CS_COUNT; cad_wait_s = t - fp_t < FP_WAIT_US ? (uint32_t)((FP_WAIT_US - (t - fp_t)) / 1000000) + 3 : 3; break;
    case FP_WARN: c = CS_COUNT; cad_wait_s = 3; break;
    case FP_FAKE: c = CS_VR; break;
    case FP_DONE: c = CS_DONE; break;
    case FP_ABORT: c = t - fp_start > FP_LATEST_US ? CS_LATE : CS_ERROR; break;
    default: break;
    }
    cad_code = c;
    fp_quest(t);
}
#endif
static void fp_abort(const char *why)
{
    hs_fake_stop();
    fp_st = FP_ABORT;
    fp_log(why);
#ifdef PARTIDA
    fp_tell(hs.now_us() - fp_start > FP_LATEST_US ? TX_LATE : TX_ERROR);
#else
    fp.notify("psvr_probe: NO se fingira el visor\nMira hmd.txt");
#endif
}

// rate = consultas en el ultimo segundo, o -1 si no hay dato nuevo.
#ifdef AC7
static bool fp_go(uint64_t t)      // lo mismo que al acabar la cuenta atras
{
    uint32_t user = 0;
    if (!fp.prepare(&user)) { fp_abort("PLAN: preparacion fallida; no se finge"); return false; }
#ifdef PARTIDA
    if (!sg_go('C')) { fp_abort("PLAN: no se pudo escribir la marca del seguro; no se finge"); return false; }
#endif
    fp_log("PLAN: INICIO, sceHmdGetDeviceInformation responde visor LISTO, la ventana se finge, la camara se finge entera sin llamar a la real y las consultas por identificador, de campo de vision y de ojos tendran exito, con cabeza simulada desde el principio, hasta completar los tramos de VR (90 s como mucho); el modo de video VR y la reproyeccion se retienen siempre");
    t = hs.now_us();
    fp_st = FP_FAKE; fp_t = t;
    hs_fake_start(t + FP_FAKE_US, user);
    return true;
}
#endif
static void fp_tick(int32_t rate)
{
    uint64_t t = hs.now_us();
#ifdef AC7
    dl_can = (fp_st == FP_STEADY || fp_st == FP_COUNT || fp_st == FP_WARN) && fp_alive(t); uint32_t one = 1;
#ifdef FARPOINT
    dl_can = dl_can && hs_f[HS_INFO_FN].slots && hs_f[OB_CAMERA].slots && hs_f[FO_FIRST + FO_OVER].slots;      // la ventana puede llegar antes que los demas ganchos
    fp_waits = fp_st == FP_STEADY || fp_st == FP_COUNT || fp_st == FP_WARN; if (fp_st == FP_ABORT && dl_ask == 1) dl_ask = 4;
#endif
    if (dl_ask == 1 && dl_can && __atomic_compare_exchange_n(&dl_ask, &one, 2, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) {
        fp_log("PLAN: el juego ya pide el visor; se empieza sin esperar mas");
        if (fp_st == FP_STEADY) { fp_st = FP_COUNT; fp_report(t); }      // el seguro anota primero que el arranque fue bien
        bool ok = md_buf || fp.memory(); if (!ok) fp_abort("PLAN: sin memoria para la medida; no se finge y el intento no se gasta"); else ok = fp_go(t);
        __atomic_store_n(&dl_ask, ok ? 3 : 4, __ATOMIC_SEQ_CST); return;
    }
#endif
#ifdef PARTIDA
    if (fp_st != FP_OFF) fp_report(t);
    if (rate >= 0) {
        if (rate >= pf->rate_lo && rate <= pf->rate_hi) { fp_good++; fp_bad = 0; } else { fp_bad++; fp_good = 0; }
        rate = -1;
    }
#endif
    if (rate >= 0) {
        if (rate >= 50 && rate <= 70) { fp_good++; fp_bad = 0; } else { fp_bad++; fp_good = 0; }
    }
    if ((fp_st == FP_STEADY || fp_st == FP_COUNT) && t - fp_start > FP_LATEST_US) {
        fp_abort("PLAN: el menu no estuvo estable a tiempo; no se finge");
        return;
    }
    switch (fp_st) {
    case FP_STEADY:
        if (fp_good < FP_STEADY_S) break;
        fp_st = FP_COUNT; fp_t = t;
        fp_log(FP_WAIT_US < 60000000ull ? "PLAN: ritmo de menu estable; empieza la espera de 10 s" : "PLAN: ritmo de menu estable; empieza la espera de 60 s");
#ifdef PARTIDA
        fp_tell(TX_COUNT);
#else
        fp.notify("psvr_probe: en 60 s se fingira un visor\nQuedate en el menu principal");
#endif
        break;
    case FP_COUNT:
        if (fp_bad >= 2) { fp_st = FP_STEADY; fp_log("PLAN: ritmo alterado (carga?); se reinicia la espera"); break; }
        if (t - fp_t < FP_WAIT_US) break;
#ifdef CADENA
        if (!fp_alive(t)) {               // sin la Quest delante no se empieza ni se gasta el intento
            static bool said; if (!said) { said = true; fp_log("PLAN: esperando la senal de la Quest");
#ifndef PARTIDA
                fp.notify("psvr_probe: abre la app en la Quest\nEsperando su senal");
#endif
            }
            break;
        }
#endif
        if (!md_buf && !fp.memory()) { fp_abort("PLAN: sin memoria para la medida; no se finge y el intento no se gasta"); break; }
        fp_st = FP_WARN; fp_t = t;
        fp_log("PLAN: aviso; se empieza a fingir en 3 s");
#ifdef PARTIDA
#elif defined CADENA
        fp.notify("psvr_probe: EMPIEZA LA VR, unos 3 minutos\nMira en la Quest");
#else
        fp.notify("psvr_probe: FINGIENDO VISOR, CAMARA Y CABEZA 1 minuto\nNo toques nada");
#endif
        break;
    case FP_WARN: {
        if (t - fp_t < FP_WARN_US) break;
#ifdef AC7
        fp_go(t);
#else
        uint32_t user = 0;
        if (!fp.prepare(&user)) { fp_abort("PLAN: preparacion fallida; no se finge"); break; }
#ifdef PARTIDA
        if (!sg_go('C')) { fp_abort("PLAN: no se pudo escribir la marca del seguro; no se finge"); break; }
#endif
        fp_log("PLAN: INICIO, sceHmdGetDeviceInformation responde visor LISTO, la ventana se finge, la camara se finge entera sin llamar a la real y las consultas por identificador, de campo de vision y de ojos tendran exito, con cabeza simulada desde el principio, hasta completar los tramos de VR (90 s como mucho); el modo de video VR y la reproyeccion se retienen siempre");
        t = hs.now_us();
        fp_st = FP_FAKE; fp_t = t;
        hs_fake_start(t + FP_FAKE_US, user);
#endif
        break;
    }
    case FP_FAKE:
        if (t - fp_t < FP_FAKE_US && __atomic_load_n(&hs_fake_until, __ATOMIC_ACQUIRE)) break;
        hs_fake_stop();
        fp_st = FP_DONE;
        fp_log(hs_stopped == 5 ? "PLAN: FIN pedido desde la Quest, vuelve la respuesta real" : hs_stopped == 6 ? "PLAN: FIN por falta de senal de la Quest, vuelve la respuesta real" : hs_stopped == 3 ? "PLAN: FIN, todos los tramos de VR completados, vuelve la respuesta real" : hs_stopped == 2 ? "PLAN: FIN por tope de camara, vuelve la respuesta real" : hs_stopped == 4 ? "PLAN: FIN por tope de ventanas, vuelve la respuesta real" : hs_stopped ? "PLAN: FIN por tope de reaperturas, vuelve la respuesta real" : "PLAN: FIN, vuelve la respuesta real");
#ifndef PARTIDA
        fp.notify("psvr_probe: respuesta real restaurada\nEspera al aviso final");
#endif
        break;
    default: break;
    }
}

// true si alguna linea de config.txt es exactamente "spoof=1" (admite espacios al final).
static bool cfg_spoof(const char *b)
{
    bool start = true;
    for (; *b; b++) {
        if (start) {
            const char *k = "spoof=1", *q = b;
            while (*k && *q == *k) { q++; k++; }
            if (!*k) {
                while (*q == ' ' || *q == '\t' || *q == '\r') q++;
                if (*q == 0 || *q == '\n') return true;
            }
        }
        start = *b == '\n';
    }
    return false;
}
