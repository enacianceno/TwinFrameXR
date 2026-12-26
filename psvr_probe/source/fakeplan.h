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

#define FP_STEADY_S    5
#define FP_WAIT_US     60000000ull
#define FP_WARN_US     3000000ull
#ifdef PARTIDA
#define FP_FAKE_US     3900000000ull  // tope de 65 minutos; lo normal es que se pida salir desde la Quest
#define FP_LATEST_US   600000000ull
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

static fp_api   fp;
static fp_state fp_st = FP_OFF;
static uint64_t fp_start, fp_t;
static int      fp_good, fp_bad;

static void fp_log(const char *s) { mw_line(hs.now_us()); mw_s(s); mw_c('\n'); mw_flush(); }
static void fp_init(bool spoof) { fp_start = hs.now_us(); fp_st = spoof ? FP_STEADY : FP_OFF; }
static void fp_abort(const char *why)
{
    hs_fake_stop();
    fp_st = FP_ABORT;
    fp_log(why);
    fp.notify("psvr_probe: NO se fingira el visor\nMira hmd.txt");
}

// rate = consultas en el ultimo segundo, o -1 si no hay dato nuevo.
static void fp_tick(int32_t rate)
{
    uint64_t t = hs.now_us();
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
        fp_log("PLAN: ritmo de menu estable; empieza la espera de 60 s");
        fp.notify("psvr_probe: en 60 s se fingira un visor\nQuedate en el menu principal");
        break;
    case FP_COUNT:
        if (fp_bad >= 2) { fp_st = FP_STEADY; fp_log("PLAN: ritmo alterado (carga?); se reinicia la espera"); break; }
        if (t - fp_t < FP_WAIT_US) break;
#ifdef CADENA
        if (!cad_alive(t)) {               // sin la Quest delante no se empieza ni se gasta el intento
            static bool said; if (!said) { said = true; fp_log("PLAN: esperando la senal de la Quest"); fp.notify("psvr_probe: abre la app en la Quest\nEsperando su senal"); }
            break;
        }
#endif
        if (!md_buf && !fp.memory()) { fp_abort("PLAN: sin memoria para la medida; no se finge y el intento no se gasta"); break; }
        fp_st = FP_WARN; fp_t = t;
        fp_log("PLAN: aviso; se empieza a fingir en 3 s");
#ifdef PARTIDA
        fp.notify("psvr_probe: EMPIEZA LA VR, hasta 1 hora\nPara salir: A o X de la Quest, 2 segundos");
#elif defined CADENA
        fp.notify("psvr_probe: EMPIEZA LA VR, unos 3 minutos\nMira en la Quest");
#else
        fp.notify("psvr_probe: FINGIENDO VISOR, CAMARA Y CABEZA 1 minuto\nNo toques nada");
#endif
        break;
    case FP_WARN: {
        if (t - fp_t < FP_WARN_US) break;
        uint32_t user = 0;
        if (!fp.prepare(&user)) { fp_abort("PLAN: preparacion fallida; no se finge"); break; }
        fp_log("PLAN: INICIO, sceHmdGetDeviceInformation responde visor LISTO, la ventana se finge, la camara se finge entera sin llamar a la real y las consultas por identificador, de campo de vision y de ojos tendran exito, con cabeza simulada desde el principio, hasta completar los tramos de VR (90 s como mucho); el modo de video VR y la reproyeccion se retienen siempre");
        t = hs.now_us();
        fp_st = FP_FAKE; fp_t = t;
        hs_fake_start(t + FP_FAKE_US, user);
        break;
    }
    case FP_FAKE:
        if (t - fp_t < FP_FAKE_US && __atomic_load_n(&hs_fake_until, __ATOMIC_ACQUIRE)) break;
        hs_fake_stop();
        fp_st = FP_DONE;
        fp_log(hs_stopped == 5 ? "PLAN: FIN pedido desde la Quest, vuelve la respuesta real" : hs_stopped == 6 ? "PLAN: FIN por falta de senal de la Quest, vuelve la respuesta real" : hs_stopped == 3 ? "PLAN: FIN, todos los tramos de VR completados, vuelve la respuesta real" : hs_stopped == 2 ? "PLAN: FIN por tope de camara, vuelve la respuesta real" : hs_stopped == 4 ? "PLAN: FIN por tope de ventanas, vuelve la respuesta real" : hs_stopped ? "PLAN: FIN por tope de reaperturas, vuelve la respuesta real" : "PLAN: FIN, vuelve la respuesta real");
        fp.notify("psvr_probe: respuesta real restaurada\nEspera al aviso final");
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
