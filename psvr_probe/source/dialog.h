// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// dialog.h: ventana de configuracion del visor (libSceHmdSetupDialog), v1.15.
// Lo incluye hookslots.h.
//
// Con la ventana de tiempo activa, sceHmdSetupDialogOpen NO llega a la consola:
// se simula una "sesion" y las demas funciones contestan de acuerdo con ella.
//
//   Open -> 0 ; estado 2 (en marcha) 1 s ; estado 3 (terminada) ; resultado 0 (OK)
//
// Todo o nada: si falta el gancho de alguna funcion necesaria no se finge ninguna.
// Una sesion empezada siempre termina, aunque venza el plazo:
//  - vence con la ventana "en marcha": termina en el acto con 1 (cancelada), que es
//    lo coherente con un visor que vuelve a constar como no detectado;
//  - vence ya terminada: el resultado decidido no cambia.
// Initialize y Terminate van siempre a la libreria real, que asi queda equilibrada.
//
// Fuentes:
//  firmas y estructuras   shadPS4 hmd_setup_dialog.h
//  estados y resultados   OpenOrbis _types/common_dialog.h y shadPS4 commondialog.h
//  errores 0x80B800xx     shadPS4 commondialog.h; cuando se devuelven, msgdialog.cpp
//  1 s "en marcha": eleccion propia, no es un valor de Sony.
#pragma once

enum { DL_INIT = 6, DL_OPEN, DL_UPDATE, DL_GETSTATUS, DL_RESULT, DL_CLOSE, DL_TERM };
#define DL_ST_INITIALIZED 1u
#define DL_ST_RUNNING     2u
#define DL_ST_FINISHED    3u
#define DL_E_NOT_FINISHED  0x80B80005ull
#define DL_E_INVALID_STATE 0x80B80006ull
#define DL_E_NOT_RUNNING   0x80B8000Bull
#define DL_E_ARG_NULL      0x80B8000Dull
#define DL_RUN_US   1000000ull
#define DL_MAX_ALL  100     // v1.22: tope de seguridad. Con 1 s por ventana, 60 s no dan para tantas: se deja de fingir TODO

#ifdef FARPOINT      // fp-0.2, DL_WAIT: el juego pide el visor a los 6 s de arrancar. Mientras no este la Quest se le dice que la ventana sigue abierta; al llegar, empieza la VR.
enum { DL_NONE, DL_RUN, DL_OK, DL_CANCEL, DL_HOLD, DL_WAIT };
#define DL_SHOWN(s) ((s) == DL_RUN || (s) == DL_HOLD || (s) == DL_WAIT)
static volatile uint32_t dl_ask;
#else
enum { DL_NONE, DL_RUN, DL_OK, DL_CANCEL, DL_HOLD };
#define DL_SHOWN(s) ((s) == DL_RUN || (s) == DL_HOLD)
#endif
// v1.37, DL_HOLD: al terminar la VR el juego pide «Conecta PlayStation VR». Esa primera ventana no se ensena: al juego se le dice que sigue abierta, que es
// donde se quedaba siempre hasta que alguien la cerraba. No se contesta "cancelada": en T2g el juego la volvio a pedir a los 0,15 s, sin fin.
// Si a los DL_HOLD_US nadie ha cerrado el juego, termina como cancelada y la siguiente ya es la de la consola. Solo una vez por arranque.
#define DL_HOLD_US 600000000ull
static bool dl_held;
static volatile int      dl_ses = DL_NONE;
static volatile uint64_t dl_open_t;
static volatile uint32_t dl_count;                 // ventanas fingidas
static volatile uint64_t dl_prev_t;                // apertura de la anterior
static volatile uint32_t dl_last[2] = { ~0u, ~0u }; // ultimo estado escrito

static void dl_note(const char *s)
{
    hs_txt x; x.n = 0;
    tx_t(&x, hs.now_us()); tx_s(&x, s); tx_c(&x, '\n');
    hs.emit_now(x.b, x.n);
}
static bool dl_window(uint64_t t)
{
    uint64_t until = __atomic_load_n(&hs_fake_until, __ATOMIC_ACQUIRE);
    return until && t < until;
}
static bool dl_hooked(void)
{
    return hs_f[DL_OPEN].slots && hs_f[DL_RESULT].slots && (hs_f[DL_UPDATE].slots || hs_f[DL_GETSTATUS].slots);
}
static void dl_end(int to, const char *why)
{
    int from = DL_RUN;
    if (__atomic_compare_exchange_n(&dl_ses, &from, to, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) dl_note(why);
}
// Estado actual de la sesion; aqui es donde termina sola.
static int dl_now(void)
{
#ifdef FARPOINT
    if (__atomic_load_n(&dl_ses, __ATOMIC_SEQ_CST) == DL_WAIT) {
        uint64_t t = hs.now_us(); int from = DL_WAIT;
        if (dl_ask == 3 && dl_window(t)) { dl_open_t = t; if (__atomic_compare_exchange_n(&dl_ses, &from, DL_RUN, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) dl_note("VENTANA: visor simulado en marcha; la espera termina"); }
        else if (dl_ask >= 3 || hs_closed) { if (__atomic_compare_exchange_n(&dl_ses, &from, DL_CANCEL, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) dl_note("VENTANA: no se pudo empezar; termina como CANCELADA"); }
    }
#endif
    if (__atomic_load_n(&dl_ses, __ATOMIC_SEQ_CST) == DL_HOLD && hs_since(hs.now_us(), dl_open_t) >= DL_HOLD_US) { dl_note("VENTANA: 10 minutos sin ensenarla; termina como CANCELADA"); __atomic_store_n(&dl_ses, DL_CANCEL, __ATOMIC_SEQ_CST); }
    if (__atomic_load_n(&dl_ses, __ATOMIC_SEQ_CST) == DL_RUN) {
        uint64_t t = hs.now_us();
        if (!dl_window(t)) dl_end(DL_CANCEL, "VENTANA: vencio el plazo a medias; termina como CANCELADA");
        else if (hs_since(t, dl_open_t) >= DL_RUN_US) {
            dl_end(DL_OK, "VENTANA: termina con resultado OK (fingido)");
        }
    }
    return __atomic_load_n(&dl_ses, __ATOMIC_SEQ_CST);
}

static void dl_in(int i, uint32_t n, const uint64_t *a)
{
    hs_txt x; x.n = 0;
    tx_call(&x, hs.now_us(), "ENTRA", i, n, a); tx_c(&x, '\n');
    hs.emit_now(x.b, x.n);
}
static void dl_out(int i, uint32_t n, const uint64_t *a, const char *what, uint64_t r, const char *tag, int32_t result)
{
    hs_txt x; x.n = 0;
    tx_call(&x, hs.now_us(), what, i, n, a); tx_s(&x, " -> "); tx_x(&x, (uint32_t)r);
    if (result >= 0) { tx_s(&x, " resultado="); tx_u(&x, (uint32_t)result); }
    tx_s(&x, tag); tx_c(&x, '\n');
    hs.emit_now(x.b, x.n);
}
#define DL_TAG(f) ((f) ? " FINGIDO" : " REAL")

// Abre una sesion fingida, o dice por que no.
#ifdef AC7
// v0.6: el jugador entra en el modo VR antes de que el visor simulado haya empezado (AC7_vr3: a los 50 s; faltaba medio minuto y salio la ventana real).
// Que el juego pida el visor es la mejor senal de que ya se puede empezar: se pide al hilo de observacion y este hilo del juego espera 3 s como mucho.
#define DL_ASK_US 3000000ull
#ifndef FARPOINT
static volatile uint32_t dl_ask;      // 0 nada, 1 pedido, 2 empezando, 3 empezado, 4 no se pudo
#endif
static volatile bool dl_can;          // fakeplan.h: esperando en el menu y con la Quest conectada
#ifdef FARPOINT
static volatile bool fp_waits;        // fakeplan.h: con spoof=1 y aun sin empezar
#endif
static void dl_early(void)
{
    uint32_t z = 0; if (!dl_can || hs_fake_ever || !dl_hooked() || !__atomic_compare_exchange_n(&dl_ask, &z, 1, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) return;
    dl_note("VENTANA: el juego pide el visor antes de tiempo; se empieza ya"); uint64_t t = hs.now_us();
    while (dl_ask < 3 && !hs_closed && hs_since(hs.now_us(), t) < DL_ASK_US) hs.sleep_us(2000);
    uint32_t one = 1; __atomic_compare_exchange_n(&dl_ask, &one, 0, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);      // nadie lo ha cogido: se olvida
    hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, dl_window(hs.now_us()) ? "VENTANA: visor simulado en marcha a los us=" : "VENTANA: NO se pudo empezar a tiempo; sale la de la consola; us="); tx_u(&x, hs_since(hs.now_us(), t)); tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
}
#endif
static bool dl_try_open(uint64_t param)
{
#ifdef FARPOINT
    (void)dl_early; uint32_t z0 = 0;
    if (param && !dl_window(hs.now_us()) && !hs_fake_ever && fp_waits && dl_hooked() && __atomic_compare_exchange_n(&dl_ask, &z0, 1, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) {
        __atomic_add_fetch(&dl_count, 1, __ATOMIC_SEQ_CST); dl_open_t = hs.now_us(); __atomic_store_n(&dl_ses, DL_WAIT, __ATOMIC_SEQ_CST); dl_note("VENTANA: el juego pide el visor; espera a la Quest sin ensenar nada"); return true;
    }
#elif defined AC7
    if (param && !dl_window(hs.now_us())) dl_early();
#endif
#ifdef PARTIDA
    if (param && !dl_held && hs_fake_ever && !dl_window(hs.now_us()) && dl_hooked()) {
        dl_held = true; dl_open_t = hs.now_us(); __atomic_store_n(&dl_ses, DL_HOLD, __ATOMIC_SEQ_CST); dl_note("VENTANA: el juego pide conectar el visor al salir; no se ensena"); return true;
    }
#endif
    if (!dl_window(hs.now_us())) return false;
    if (!param) return false;                       // que conteste la libreria real
    if (!dl_hooked()) { dl_note("VENTANA: faltan ganchos; NO se finge ninguna funcion"); return false; }
    hs_fn st = hs_f[DL_GETSTATUS].real;
    uint32_t s = st ? (uint32_t)st(0, 0, 0, 0, 0, 0) : 0;
    if (s != DL_ST_INITIALIZED && s != DL_ST_FINISHED) { dl_note("VENTANA: la libreria real no esta preparada; NO se finge"); return false; }
    uint32_t z = 0;
    if (hs_count(&hs_b_dlg, hs.now_us()) > DL_MAX_ALL) {
        if (__atomic_compare_exchange_n(&hs_stopped, &z, 4, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) dl_note("TOPE: el juego ha abierto la ventana 100 veces en 10 minutos; se deja de fingir");
        hs_fake_stop();
        return false;
    }
    __atomic_add_fetch(&dl_count, 1, __ATOMIC_SEQ_CST);
    dl_prev_t = dl_open_t;
    dl_open_t = hs.now_us();
    __atomic_store_n(&dl_ses, DL_RUN, __ATOMIC_SEQ_CST);
    return true;
}

static __attribute__((noinline)) uint64_t dl_hook_open(HS_ARGS)
{
    __atomic_add_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL);
    ob_gap_end();
    uint32_t n = __atomic_add_fetch(&hs_f[DL_OPEN].calls, 1, __ATOMIC_RELAXED);
    uint64_t a[4] = { a1, a2, a3, a4 };
    bool sync = n <= HS_SYNC_MAX;
    if (sync) {
        hs_txt x; x.n = 0;
        tx_call(&x, hs.now_us(), "ENTRA", DL_OPEN, n, a);
        if (a1) {   // OrbisHmdSetupDialogParam: base (48 bytes), size, user_id, disable_handover_screen
            tx_s(&x, " base="); tx_u(&x, *(const uint64_t *)a1);
            tx_s(&x, " tam="); tx_u(&x, *(const uint64_t *)(a1 + 48));
            tx_s(&x, " usuario="); tx_x(&x, *(const uint32_t *)(a1 + 56));
            tx_s(&x, " sin_pantalla_de_cambio="); tx_u(&x, *(const uint8_t *)(a1 + 60));
        }
        tx_c(&x, '\n');
        hs.emit_now(x.b, x.n);
    }
    uint64_t r; bool f = false;
    int s0 = dl_now();
    if (DL_SHOWN(s0)) { r = DL_E_INVALID_STATE; f = true; }
    else {
        __atomic_store_n(&dl_ses, DL_NONE, __ATOMIC_SEQ_CST);   // la sesion anterior ya habia terminado
        f = dl_try_open(a1);
        r = f ? 0 : hs_f[DL_OPEN].real(a1, a2, a3, a4, a5, a6);
    }
    if (sync) dl_out(DL_OPEN, n, a, "SALE ", r, DL_TAG(f), -1);
    __atomic_sub_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL);
    return r;
}

static uint64_t dl_status(int i, HS_ARGS)
{
    __atomic_add_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL);
    uint32_t n = __atomic_add_fetch(&hs_f[i].calls, 1, __ATOMIC_RELAXED);
    int s = dl_now();
    uint64_t r = s == DL_NONE ? hs_f[i].real(a1, a2, a3, a4, a5, a6) : DL_SHOWN(s) ? DL_ST_RUNNING : DL_ST_FINISHED;
    // Se consulta en cada fotograma: se escribe en el acto, pero solo si cambia.
    uint32_t sig = (uint32_t)r | (s != DL_NONE ? 0x40000000u : 0);
    if (__atomic_exchange_n(&dl_last[i - DL_UPDATE], sig, __ATOMIC_SEQ_CST) != sig) {
        uint64_t a[4] = { a1, a2, a3, a4 };
        dl_out(i, n, a, "ESTADO", r, DL_TAG(s != DL_NONE), -1);
    }
    __atomic_sub_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL);
    return r;
}
static __attribute__((noinline)) uint64_t dl_hook_update(HS_ARGS) { return dl_status(DL_UPDATE, a1, a2, a3, a4, a5, a6); }
static __attribute__((noinline)) uint64_t dl_hook_getstatus(HS_ARGS) { return dl_status(DL_GETSTATUS, a1, a2, a3, a4, a5, a6); }

static __attribute__((noinline)) uint64_t dl_hook_result(HS_ARGS)
{
    __atomic_add_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL);
    uint32_t n = __atomic_add_fetch(&hs_f[DL_RESULT].calls, 1, __ATOMIC_RELAXED);
    uint64_t a[4] = { a1, a2, a3, a4 }, r;
    if (n <= HS_SYNC_MAX) dl_in(DL_RESULT, n, a);
    int s = dl_now();
    int32_t res = -1;
    if (s == DL_NONE) r = hs_f[DL_RESULT].real(a1, a2, a3, a4, a5, a6);
    else if (DL_SHOWN(s)) r = DL_E_NOT_FINISHED;
    else if (!a1) r = DL_E_ARG_NULL;
    else { *(uint32_t *)a1 = s == DL_OK ? 0 : 1; r = 0; }   // solo `result`; reserved no se toca
    if ((int32_t)r >= 0 && a1) res = (int32_t)*(const uint32_t *)a1;
    if (n <= HS_SYNC_MAX) dl_out(DL_RESULT, n, a, "SALE ", r, DL_TAG(s != DL_NONE), res);
    __atomic_sub_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL);
    return r;
}

static __attribute__((noinline)) uint64_t dl_hook_close(HS_ARGS)
{
    __atomic_add_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL);
    uint32_t n = __atomic_add_fetch(&hs_f[DL_CLOSE].calls, 1, __ATOMIC_RELAXED);
    uint64_t a[4] = { a1, a2, a3, a4 }, r;
    if (n <= HS_SYNC_MAX) dl_in(DL_CLOSE, n, a);
    int s = dl_now();
    if (s == DL_NONE) r = hs_f[DL_CLOSE].real(a1, a2, a3, a4, a5, a6);
    else if (s == DL_RUN) { dl_end(DL_CANCEL, "VENTANA: la cierra el juego; termina como CANCELADA"); r = 0; }
#ifdef FARPOINT
    else if (s == DL_WAIT) { uint32_t one = 1; __atomic_store_n(&dl_ses, DL_CANCEL, __ATOMIC_SEQ_CST); __atomic_compare_exchange_n(&dl_ask, &one, 0, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST); r = 0; }
#endif
    else if (s == DL_HOLD) { __atomic_store_n(&dl_ses, DL_CANCEL, __ATOMIC_SEQ_CST); r = 0; }
    else r = DL_E_NOT_RUNNING;
    if (n <= HS_SYNC_MAX) dl_out(DL_CLOSE, n, a, "SALE ", r, DL_TAG(s != DL_NONE), -1);
    __atomic_sub_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL);
    return r;
}

static __attribute__((noinline)) uint64_t dl_hook_term(HS_ARGS)
{
    if (__atomic_exchange_n(&dl_ses, DL_NONE, __ATOMIC_SEQ_CST) != DL_NONE) dl_note("VENTANA: sesion fingida cerrada; sigue la libreria real");
    uint64_t r = hs_pass(DL_TERM, a1, a2, a3, a4, a5, a6);
    ob_gap_begin();
    return r;
}

// --- carga de la libreria ---------------------------------------------------------
// La libreria se carga justo antes de usarla. El hilo del juego que la carga espera
// aqui (1 s como mucho) a que el hilo de observacion ponga los ganchos; si no llega
// a tiempo sigue sin ellos y se ve la ventana real, como en T2d.
#define SM_LOAD       5
#define SM_HMD_DIALOG 0x00EBu          // OpenOrbis y shadPS4: libSceHmdSetupDialog
#define SM_VR_TRACKER 0xED
#define SM_WAIT_US    1000000ull
#ifdef FARPOINT
#define SM_HOLD true      // la ventana puede salir nada mas arrancar: sus ganchos tienen que estar ya
#else
#define SM_HOLD hs_fake_ever
#endif
static volatile uint32_t hs_req, hs_ack;

static __attribute__((noinline)) uint64_t sm_hook_load(HS_ARGS)
{
    __atomic_add_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL);
    __atomic_add_fetch(&hs_f[SM_LOAD].calls, 1, __ATOMIC_RELAXED);
    bool ours = (a1 & 0xffff) == SM_HMD_DIALOG;
    // v1.18: el seguimiento (0xED, OpenOrbis sysmodule.h) espera igual a que esten sus ganchos.
    bool trk = (a1 & 0xffff) == SM_VR_TRACKER && __atomic_load_n(&hs_byh_fakes, __ATOMIC_SEQ_CST);
    if (trk) { __atomic_add_fetch(&hs_stage, 1, __ATOMIC_SEQ_CST); dl_note("ENTRA sceSysmoduleLoadModule(0xED, seguimiento)"); }
    if (ours) dl_note("ENTRA sceSysmoduleLoadModule(0xEB, ventana del visor)");
    uint64_t r = hs_f[SM_LOAD].real(a1, a2, a3, a4, a5, a6);
    if (ours || trk) {
        hs_txt x; x.n = 0;
        tx_t(&x, hs.now_us()); tx_s(&x, ours ? "SALE  sceSysmoduleLoadModule(0xEB) -> " : "SALE  sceSysmoduleLoadModule(0xED) -> "); tx_x(&x, (uint32_t)r); tx_c(&x, '\n');
        hs.emit_now(x.b, x.n);
        uint64_t t = hs.now_us();
        if ((int32_t)r >= 0 && SM_HOLD) {   // tambien vencido el plazo: asi queda anotada la ventana real
            uint32_t want = __atomic_add_fetch(&hs_req, 1, __ATOMIC_SEQ_CST);
            while ((int32_t)(__atomic_load_n(&hs_ack, __ATOMIC_SEQ_CST) - want) < 0 && !hs_closed && hs.now_us() - t < SM_WAIT_US) hs.sleep_us(1000);
            x.n = 0;
            tx_t(&x, hs.now_us()); tx_s(&x, trk ? (hs_mod[HS_TRACKER] >= 0 ? "SEGUIMIENTO: ganchos listos en us=" : "SEGUIMIENTO: SIN ganchos; espera en us=")
                          : dl_hooked() ? "VENTANA: ganchos listos en us=" : "VENTANA: SIN ganchos completos; espera en us=");
            tx_u(&x, hs.now_us() - t); tx_c(&x, '\n');
            hs.emit_now(x.b, x.n);
        }
    }
    __atomic_sub_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL);
    return r;
}

// Para la etapa B: dos ventanas seguidas en los ultimos segundos = sigue en el bucle.
static uint32_t et_dialogs(void) { return dl_count; }
