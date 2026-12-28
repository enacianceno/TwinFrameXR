// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// vrmode.h: retiene el modo de video VR y el inicio de la reproyeccion (v1.23, T2l).
// Lo incluye hookslots.h antes de observe.h.
//
// 1. sceVideoOutConfigureOutputMode_: una peticion de modo VR NUNCA llega a la real. En T2i la real la
//    acepto y el sistema suspendio el juego. Dentro del plazo se contesta 0; fuera, 0x80290019.
// 2. sceVideoOutGetResolutionStatus: tras aceptar el modo, dice lo que la PS4 dijo en T2i.
// 3. sceHmdReprojectionStart y Start2dVr: NUNCA llegan a la real. Se anotan las texturas de los ojos y se
//    contesta 0. La reproyeccion real pone a cero la etiqueta de los fotogramas ya sustituidos; como no
//    corre, se hace aqui: sin eso el juego se quedaria sin bufer libre.
// 4. Muestra pequena de cada ojo (1024 lecturas de 8 bytes). Solo lectura.
// 5. Si durante la ficcion pasan 2 s sin fotogramas se envia al juego el aviso de
//    inicio de reproyeccion que el mismo registro, al ritmo de la TV. Hasta entonces solo se observa. El primero
//    deja una MARCA y cada linea dice su fase: OBSERVANDO, TRAS_AVISO o SALIDA.
// 6. Salida: vencido el plazo se siguen contestando 1-3 hasta que el juego deje la VR.
//
// Estructuras: Ghost VR ps4/agent/psvr1.h y AstroQuest hmd.h (coinciden); descriptor de textura: GCN T#.
// Solo hechos de interfaz.
#pragma once
#define VR_E_MODE  0x80290019u    // modo de salida no disponible (Ghost VR)
#define VR_E_NULL  0x81110008u    // parametro nulo (shadPS4)
#define VR_PTS     1024
#define VR_MIN_DISTINCT 16        // valores distintos para decir "con contenido"
#define VR_MAX_SAMPLES  300       // 60 s a 4 por segundo y de sobra
#define VR_GAP_US  250000ull      // entre muestras, pasadas las 3 primeras
#define VR_IDLE_US 500000ull      // sin fotograma nuevo: la muestra la toma el hilo de observacion
#define VR_STUCK_US 2000000ull    // salida: sin fotogramas durante este tiempo
#define VR_WAKES   600            // salida: avisos de desbloqueo como mucho (10 s a 60/s)
#define VR_MAX_CAM 5000           // aperturas de camara en 10 minutos mientras se finge
#ifndef VR_ADDR
#define VR_ADDR(x) (x)
#endif

#ifndef VR_REAL_MIN
#define VR_REAL_MIN 256           // ancho y alto desde los que una textura cuenta como de tamano real
#endif
#define VR_TEX_LINES 200          // lineas de cambio de textura como mucho

typedef struct { uint64_t addr, bytes; uint32_t w, h, pitch, dfmt, nfmt, tile, type, slice, bpp; } vr_tex;
typedef struct { uint32_t t[2][8]; float uv[8]; uint64_t label, at; uint32_t n; bool two, sampled; } vr_frame;
typedef struct { uint32_t nonzero, distinct, hash; char map[17]; int32_t prot; int st; } vr_eye;   // st: 0 leido, 1 ilegible, 2 tamano no valido

static volatile int32_t  vr_port = -1;            // puerto al que se le "acepto" el modo VR
static volatile uint32_t vr_code;                 // 0x0d = 119,88 Hz, 0x23 = 89,91 Hz
static volatile uint32_t vr_held, vr_accepted, vr_refused, vr_others, vr_leaves, vr_res_fakes;
static volatile uint32_t vr_starts, vr_starts2d, vr_bad_param, vr_nosync, vr_released, vr_lost, vr_cams, vr_cam_over;
static volatile uint32_t vr_live;                 // 1 = el juego entrega fotogramas o ha preparado la reproyeccion
static volatile uint64_t vr_last_start, vr_eq, vr_ok_at;
static volatile int32_t  vr_ev_id;
static volatile uint32_t vr_wakes, vr_wake_err;   // avisos de salida
static volatile uint32_t vr_nudges;               // avisos durante la ficcion
static volatile uint64_t vr_mark_at, vr_eq_at;
static uint32_t vr_mark_starts, vr_mark_samples, vr_show;   // vr_show: fotogramas que aun se detallan tras la marca
static uint64_t vr_last_sample;
static const char *vr_ok_phase;
static uint32_t vr_samples, vr_eye_ok[2], vr_diff_ok, vr_shared, vr_changed, vr_gpu_ok, vr_prev_hash[2];
static vr_frame vr_cur;
static uint64_t vr_pend[8];
static volatile uint32_t vr_lock_v;
static volatile uint64_t vr_real_at;              // ultimo fotograma con textura de tamano real en los dos ojos
static volatile uint64_t vr_real_first;           // el primero
static volatile uint32_t vr_real_n, vr_small_n;
static uint32_t vr_tex_changes, vr_tex_lines, vr_small_shown;
static bool vr_urgent;                            // muestrear en cuanto la GPU termine, sin esperar turno
static const char *vr_ok_etapa = "-";
static const char *vr_ok_como = "-";

static const char *vr_phase(void) { return hs_faking() ? (vr_mark_at ? "TRAS_AVISO" : "OBSERVANDO") : hs_fake_ever ? "SALIDA" : "SIN_FINGIR"; }
enum { OB_CAM_OPEN = 1 };
static const char *et_name(void);                 // medida.h
static uint32_t gj_avoid; static void gj_frame(uint64_t t); static void gj_tick(uint64_t t); static void gj_summary(void);   // gpujob.h
static bool cad_is_flat(bool two, const vr_tex *a); static void cad_flat_frame(uint64_t t, uint32_t n, const vr_tex *a, uint32_t w3); static bool cad_flat_on(void);
static void cad_frame(uint64_t t, uint32_t n, bool big, const vr_tex *a, const vr_tex *b, const float *uv, const float *pose, uint32_t w3); static void cad_tick(uint64_t t); static void cad_forget(void); static bool cad_gone(uint64_t t); static uint64_t cad_lab;   // cadena.h
static volatile uint32_t cad_exit_n;
static void md_frame(uint64_t t, bool big, uint32_t n, uint64_t label, const vr_tex *a, const vr_tex *b);
static void md_quit(void);
static void md_tick(uint64_t t);
static bool md_done(uint64_t t);
static void md_freed(uint64_t label);
static void tx_ph(hs_txt *x) { tx_s(x, " fase="); tx_s(x, vr_phase()); tx_s(x, " etapa="); tx_s(x, et_name()); }
static uint64_t vr_vblank(int32_t port);           // cuenta real de imagenes de la TV; 0 = no disponible
static void vr_mark_calls(void);
static bool vr_code_is(uint8_t c) { return c == 0x0d || c == 0x23; }

// Lectura: en x86 una pagina escribible tambien se puede leer.
static bool vr_can(uint64_t p, uint64_t n, int32_t need, int32_t *prot)
{
    uint64_t s, e; int32_t q = 0;
    bool ok = p && p + n > p && hs.range(p, &s, &e, &q) && (q & need) && p + n <= e;
    if (prot) *prot = q;
    return ok;
}
#define VR_RD (HS_R | HS_W)

static bool vr_lock(void)         // 50 ms como mucho
{
    for (int i = 0; i < 500; i++) {
        uint32_t z = 0;
        if (__atomic_compare_exchange_n(&vr_lock_v, &z, 1, false, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) return true;
        hs.sleep_us(100);
    }
    __atomic_add_fetch(&vr_nosync, 1, __ATOMIC_RELAXED);
    return false;
}
static void vr_unlock(void) { __atomic_store_n(&vr_lock_v, 0, __ATOMIC_RELEASE); }

// --- modo de video -----------------------------------------------------------------
// true = no llamar a la real; *r es lo que se contesta.
static bool vr_mode_before(uint64_t port, uint64_t mode, uint64_t *r)
{
    bool in = hs_faking(), rd = vr_can(mode, 16, VR_RD, NULL);
    const uint8_t *m = (const uint8_t *)mode;
    uint8_t c = rd ? m[8] : 0;
    const char *what;
    if (!rd || vr_code_is(c)) {
        __atomic_add_fetch(&vr_held, 1, __ATOMIC_SEQ_CST);
        if (rd && in) {
            __atomic_store_n(&vr_code, c, __ATOMIC_SEQ_CST);
            __atomic_store_n(&vr_port, (int32_t)port, __ATOMIC_SEQ_CST);
            __atomic_add_fetch(&vr_accepted, 1, __ATOMIC_SEQ_CST);
            *r = 0; what = "modo VR, contestado ACEPTADO";
        } else {
            __atomic_add_fetch(&vr_refused, 1, __ATOMIC_SEQ_CST);
            *r = VR_E_MODE; what = rd ? "modo VR, contestado NO DISPONIBLE" : "modo ilegible, contestado NO DISPONIBLE";
        }
    } else {
        int32_t p = (int32_t)port;
        bool leave = p >= 0 && __atomic_compare_exchange_n(&vr_port, &p, -1, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
        if (!leave && !in) return false;
        __atomic_add_fetch(leave ? &vr_leaves : &vr_others, 1, __ATOMIC_SEQ_CST);
        *r = 0; what = leave ? "vuelta al modo normal, contestado 0" : "otro modo, contestado 0";
    }
    static volatile uint32_t lines;      // las 40 primeras; el resto solo se cuenta
    if (__atomic_load_n(&lines, __ATOMIC_RELAXED) >= 40 || __atomic_add_fetch(&lines, 1, __ATOMIC_RELAXED) > 40) return true;
    hs_txt x; x.n = 0;
    tx_t(&x, hs.now_us()); tx_s(&x, "VIDEO RETENIDO (la real no se llama): "); tx_s(&x, what);
    tx_s(&x, " puerto="); tx_x(&x, (uint32_t)port); tx_s(&x, " modo=");
    if (rd) for (int i = 0; i < 4; i++) { if (i) tx_c(&x, ','); tx_x(&x, ((const uint32_t *)mode)[i]); } else tx_s(&x, "?");
    tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
    return true;
}
static bool vr_res_fake(uint64_t port, uint64_t r, uint64_t st)
{
    int32_t p = __atomic_load_n(&vr_port, __ATOMIC_SEQ_CST);
    return p >= 0 && p == (int32_t)port && (uint32_t)r == 0 && hs_can_write(st, 32);
}
static void vr_res_apply(uint64_t st)
{
    uint32_t *w = (uint32_t *)st;
    w[0] = w[2] = 1920; w[1] = w[3] = 1080; w[4] = vr_code; w[5] = 0;
    __atomic_add_fetch(&vr_res_fakes, 1, __ATOMIC_RELAXED);
}

// --- texturas ----------------------------------------------------------------------
static uint32_t vr_bpp(uint32_t dfmt)     // bytes por punto; 1 si no se conoce (muestra mas corta, nunca mas larga)
{
    static const uint8_t b[17] = { 1, 1, 2, 2, 4, 4, 4, 4, 4, 4, 4, 8, 8, 12, 16, 1, 2 };
    return dfmt < 17 ? b[dfmt] : 1;
}
static const char *vr_fmt(uint32_t d)
{
    return d == 10 ? "8_8_8_8" : d == 9 ? "2_10_10_10" : d == 8 ? "10_10_10_2" : d == 7 ? "11_11_10" : d == 6 ? "10_11_11"
         : d == 12 ? "16_16_16_16" : d == 14 ? "32_32_32_32" : "otro";
}
static void vr_decode(const uint32_t *t, vr_tex *o)
{
    o->addr = VR_ADDR(((uint64_t)(t[1] & 0x3f) << 32 | t[0]) << 8);   // 38 bits
    o->dfmt = t[1] >> 20 & 0x3f; o->nfmt = t[1] >> 26 & 0xf;
    o->w = (t[2] & 0x3fff) + 1; o->h = (t[2] >> 14 & 0x3fff) + 1;
    o->tile = t[3] >> 20 & 0x1f; o->type = t[3] >> 28;
    o->pitch = (t[4] >> 13 & 0x3fff) + 1; o->slice = t[5] & 0x1fff;
    o->bpp = vr_bpp(o->dfmt);
    o->bytes = (uint64_t)(o->pitch > o->w ? o->pitch : o->w) * o->h * o->bpp;
}
static void vr_tx_tex(int eye, uint32_t n, const uint32_t *t)
{
    vr_tex k; vr_decode(t, &k);
    hs_txt x; x.n = 0;
    tx_t(&x, hs.now_us()); tx_s(&x, "OJO "); tx_s(&x, eye ? "DER" : "IZQ"); tx_s(&x, " #"); tx_u(&x, n);
    tx_s(&x, " direccion="); tx_x(&x, (uint32_t)(k.addr >> 32)); tx_c(&x, ':'); tx_x(&x, (uint32_t)k.addr);
    tx_s(&x, " tamano="); tx_u(&x, k.w); tx_c(&x, 'x'); tx_u(&x, k.h); tx_s(&x, " paso="); tx_u(&x, k.pitch);
    tx_s(&x, " formato="); tx_u(&x, k.dfmt); tx_c(&x, '('); tx_s(&x, vr_fmt(k.dfmt)); tx_s(&x, ") numero="); tx_u(&x, k.nfmt);
    tx_s(&x, k.nfmt == 9 ? "(srgb)" : k.nfmt == 7 ? "(float)" : k.nfmt == 0 ? "(unorm)" : "(otro)");
    tx_s(&x, " organizacion="); tx_u(&x, k.tile); tx_s(&x, k.tile == 8 ? "(lineal)" : "(mosaico)");
    tx_s(&x, " tipo="); tx_u(&x, k.type); tx_s(&x, " capa="); tx_u(&x, k.slice); tx_s(&x, " bytes_minimos="); tx_u(&x, k.bytes);
    tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
    x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "   descriptor:");
    for (int i = 0; i < 8; i++) { tx_c(&x, ' '); tx_x(&x, t[i]); }
    tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
}
static bool vr_big(const vr_tex *k) { return k->w >= VR_REAL_MIN && k->h >= VR_REAL_MIN; }

// Con el cerrojo puesto, en cada fotograma. Se escribe cada textura (direccion, tamano, formato) la primera vez que
// aparece en un ojo y cada cambio de tamano o formato. Volver a un bufer ya visto solo se cuenta: un juego alterna
// dos o tres en cada fotograma.
static bool vr_tex_watch(uint32_t n, bool two, const uint32_t *l, const uint32_t *r)
{
    static vr_tex seen[2][32], last[2]; static uint32_t ns[2]; static bool was_big;
    vr_tex k[2]; vr_decode(l, &k[0]); vr_decode(r, &k[1]);
    #define SAME(a, b) ((a).w == (b).w && (a).h == (b).h && (a).dfmt == (b).dfmt && (a).nfmt == (b).nfmt)
    for (int e = 0; e < (two ? 2 : 1); e++) {
        bool shape = !SAME(k[e], last[e]), known = false;
        if (!shape && k[e].addr == last[e].addr && k[e].slice == last[e].slice) continue;
        vr_tex_changes++;
        for (uint32_t i = 0; i < ns[e] && i < 32; i++) known |= seen[e][i].addr == k[e].addr && seen[e][i].slice == k[e].slice && SAME(seen[e][i], k[e]);
        if (!known) seen[e][ns[e]++ % 32] = k[e];
        if ((shape || !known) && vr_tex_lines < VR_TEX_LINES) {
            vr_tex_lines++;
            hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "TEXTURA ojo="); tx_s(&x, e ? "DER" : "IZQ"); tx_s(&x, " fotograma="); tx_u(&x, n);
            tx_s(&x, " direccion="); tx_x(&x, (uint32_t)(k[e].addr >> 32)); tx_c(&x, ':'); tx_x(&x, (uint32_t)k[e].addr); tx_s(&x, " capa="); tx_u(&x, k[e].slice);
            tx_s(&x, " tamano="); tx_u(&x, k[e].w); tx_c(&x, 'x'); tx_u(&x, k[e].h);
            tx_s(&x, " formato="); tx_u(&x, k[e].dfmt); tx_c(&x, '('); tx_s(&x, vr_fmt(k[e].dfmt)); tx_s(&x, ") numero="); tx_u(&x, k[e].nfmt);
            tx_s(&x, " organizacion="); tx_u(&x, k[e].tile);
            if (last[e].w) { tx_s(&x, " | antes="); tx_u(&x, last[e].w); tx_c(&x, 'x'); tx_u(&x, last[e].h); tx_s(&x, " formato="); tx_u(&x, last[e].dfmt); }
            else tx_s(&x, " | primera");
            tx_ph(&x); tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
        }
        last[e] = k[e];
    }
    #undef SAME
    bool big = two && vr_big(&k[0]) && vr_big(&k[1]);
    if (big) {
        static uint32_t lines;
        if (!was_big && lines++ < 40) {
            hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "TAMANO REAL en los dos ojos desde el fotograma "); tx_u(&x, n);
            tx_ph(&x); tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
            vr_show = 3;
        }
        uint64_t at = hs.now_us();
        vr_real_n++; __atomic_store_n(&vr_real_at, at, __ATOMIC_SEQ_CST);
        if (!vr_real_first && hs_faking()) __atomic_store_n(&vr_real_first, at, __ATOMIC_SEQ_CST);
    } else vr_small_n++;
    if (big != was_big) vr_urgent = true;
    was_big = big;
    return big;
}

static void tx_f(hs_txt *x, uint32_t bits)       // 4 decimales
{
    float f; __builtin_memcpy(&f, &bits, 4);
    if (!(f > -100000.f && f < 100000.f)) { tx_x(x, bits); return; }
    if (f < 0) { tx_c(x, '-'); f = -f; }
    uint32_t v = (uint32_t)(f * 10000.f + .5f), d = v % 10000;
    tx_u(x, v / 10000); tx_c(x, '.');
    for (uint32_t k = 1000; k; k /= 10) tx_c(x, (char)('0' + d / k % 10));
}

// Con el cerrojo puesto. Lee VR_PTS palabras repartidas por toda la textura.
static uint64_t vr_buf[2][VR_PTS];
static void vr_read_eye(const uint32_t *t, uint64_t *out, vr_eye *e)
{
    static uint64_t tab[2048]; static bool used[2048];
    vr_tex k; vr_decode(t, &k);
    e->st = 2; e->nonzero = e->distinct = 0; e->hash = 2166136261u; e->prot = 0; e->map[0] = 0;
    if (k.w < 8 || k.h < 8 || k.bytes < VR_PTS * 8 || k.bytes > 64u << 20) return;
    // Todo el tramo debe estar asignado y ser legible antes de leer nada.
    for (uint64_t p = k.addr; p < k.addr + k.bytes; ) {
        uint64_t s, z; int32_t q = 0;
        if (!hs.range(p, &s, &z, &q) || z <= p || !(q & VR_RD)) { e->st = 1; e->prot = q; return; }
        e->prot = q; p = z;
    }
    uint64_t step = k.bytes / VR_PTS;
    for (int i = 0; i < 2048; i++) used[i] = false;
    for (uint32_t i = 0; i < VR_PTS; i++) {
        uint64_t off = (i * step + (step > 8 ? (i * 2654435761u >> 8) % (step - 7) : 0)) & ~7ull;
        uint64_t v = *(volatile uint64_t *)(k.addr + off);
        out[i] = v;
        e->nonzero += v != 0;
        e->hash = (e->hash ^ (uint32_t)v) * 16777619u; e->hash = (e->hash ^ (uint32_t)(v >> 32)) * 16777619u;
        uint32_t j = (uint32_t)((v * 0x9E3779B97F4A7C15ull) >> 53);
        while (used[j] && tab[j] != v) j = (j + 1) & 2047;
        if (!used[j]) { used[j] = true; tab[j] = v; e->distinct++; }
    }
    for (int b = 0; b < 16; b++) {                 // por tramos: '.' uniforme, '#' variado
        const uint64_t *q = out + b * (VR_PTS / 16); bool same = true;
        for (int i = 1; i < VR_PTS / 16; i++) same &= q[i] == q[0];
        e->map[b] = same ? '.' : '#';
    }
    e->map[16] = 0; e->st = 0;
}
// Zona de cada ojo dentro de su textura, en puntos. El juego la da como uv = tangente * escala + desplazamiento
// (AstroQuest) y las tangentes son las que se le entregaron (sceHmdGetFieldOfView). Ghost VR usa la misma
// estructura como desplazamiento..desplazamiento+escala: se prueba si la primera no cabe en la textura.
static bool vr_zone(const float *u, int eye, int how, float *z)
{
    const float out = 1.20743f, in = 1.181346f, ver = 1.262872f, e = 0.02f;
    float x0 = how ? 0.f : eye ? -in : -out, x1 = how ? 1.f : eye ? out : in, y0 = how ? 0.f : -ver, y1 = how ? 1.f : ver;
    z[0] = u[2] + u[0] * x0; z[1] = u[2] + u[0] * x1; z[2] = u[3] + u[1] * y0; z[3] = u[3] + u[1] * y1;
    for (int k = 0; k < 4; k += 2) if (z[k] > z[k + 1]) { float s = z[k]; z[k] = z[k + 1]; z[k + 1] = s; }
    for (int k = 0; k < 4; k++) {
        if (!(z[k] >= -e && z[k] <= 1 + e)) return false;
        z[k] = z[k] < 0 ? 0 : z[k] > 1 ? 1 : z[k];
    }
    return z[1] - z[0] > 0.05f && z[3] - z[2] > 0.05f;
}
static bool vr_zone2(const float *uv, float z[2][4], int *how)
{
    *how = 0;
    if (vr_zone(uv, 0, 0, z[0]) && vr_zone(uv + 4, 1, 0, z[1])) return true;
    *how = 1;
    return vr_zone(uv, 0, 1, z[0]) && vr_zone(uv + 4, 1, 1, z[1]);
}
// Una sola textura para los dos ojos. Dice por que consta el contenido de cada uno, o NULL si no se puede asegurar.
//  - una zona encima de la otra: en memoria van una detras de otra, sea cual sea la organizacion;
//  - una al lado de la otra: se lee un bloque de 256 filas en 16 tramos de 16 filas. En los mosaicos de la PS4 (celdas
//    de 64, 128 o 256 filas) cada tramo es una columna, asi que si TODOS varian hay contenido a los dos lados;
//    en lineal cada tramo lleva filas enteras y se mira por separado cada mitad;
//  - la misma zona para los dos: ven la misma imagen.
static const char *vr_shared_eyes(const vr_frame *f, const vr_tex *k, const bool *good, const vr_eye *e)
{
    float z[2][4]; int how;
    if (!good[0] || !good[1] || !vr_big(k) || ((f->t[0][5] ^ f->t[1][5]) & 0x1fff) || !vr_zone2(f->uv, z, &how)) return NULL;
    const float g = 0.01f;
    #define NEAR(a, b) ((a) - (b) < g && (b) - (a) < g)
    if (NEAR(z[0][0], z[1][0]) && NEAR(z[0][1], z[1][1]) && NEAR(z[0][2], z[1][2]) && NEAR(z[0][3], z[1][3])) return "los dos ven la misma zona, con contenido";
    #undef NEAR
    if (z[0][3] <= z[1][2] + g || z[1][3] <= z[0][2] + g) {
        bool in[2] = { false, false };
        for (int i = 0; i < 2; i++) for (int b = 0; b < 16; b++) in[i] |= b / 16.f >= z[i][2] && (b + 1) / 16.f <= z[i][3] && e->map[b] == '#';
        return in[0] && in[1] ? "zonas una sobre otra, las dos con contenido" : NULL;
    }
    if (!(z[0][1] <= z[1][0] + g || z[1][1] <= z[0][0] + g) || k->h < 256) return NULL;
    uint64_t row = (uint64_t)(k->pitch > k->w ? k->pitch : k->w) * k->bpp, base = k->addr + row * ((k->h - 256) / 2);
    base = (base + 7) & ~7ull;
    if (k->tile == 8) {
        for (int i = 0; i < 2; i++) {
            uint64_t x0 = ((uint64_t)(z[i][0] * k->w) * k->bpp + 7) & ~7ull, len = (uint64_t)((z[i][1] - z[i][0]) * k->w) * k->bpp & ~7ull, first = 0; bool vary = false;
            if (len < 16) return NULL;
            for (uint32_t j = 0; j < 512; j++) {
                uint64_t v = *(volatile uint64_t *)((base + row * (j % 255) + x0 + (uint64_t)(j * 2654435761u >> 8) % (len - 8)) & ~7ull);
                if (!j) first = v; else vary |= v != first;
            }
            if (!vary) return NULL;
        }
        return "una al lado de otra, las dos con contenido";
    }
    for (int s = 0; s < 16; s++) {
        uint64_t p = base + row * 16 * (uint64_t)s, n = row * 16 / 8 - 1, first = *(volatile uint64_t *)(p & ~7ull); bool vary = false;
        for (uint32_t j = 1; j < 128; j++) vary |= *(volatile uint64_t *)((p + (uint64_t)(j * 2654435761u >> 4) % n * 8) & ~7ull) != first;
        if (!vary) return NULL;
    }
    return "una al lado de otra, contenido en todas las columnas";
}
static void vr_sample(const char *who)
{
    vr_frame *f = &vr_cur;
    if (!f->n || f->sampled || vr_samples >= VR_MAX_SAMPLES || vr_ok_at || md_quiet) return;   // tampoco con registro minimo
    static vr_eye e[2]; vr_tex a, b;
    vr_decode(f->t[0], &a); vr_decode(f->t[1], &b);
    // Las de 1x1 no se pueden leer: 3 muestras para que conste y no gastan el cupo de las demas.
    if (a.w < 8 && a.h < 8 && b.w < 8 && b.h < 8 && ++vr_small_shown > 3) { f->sampled = true; vr_urgent = false; return; }
    vr_samples++; vr_last_sample = hs.now_us();
    bool gpu = vr_can(f->label, 8, VR_RD, NULL) && *(volatile uint64_t *)f->label != 0;
    f->sampled = gpu;                    // sin terminar: se vuelve a mirar
    if (gpu) vr_urgent = false;
    bool shared = a.addr == b.addr;
    vr_read_eye(f->t[0], vr_buf[0], &e[0]);
    if (f->two) vr_read_eye(f->t[1], vr_buf[1], &e[1]);
    uint32_t diff = 0;
    bool both = f->two && !e[0].st && !e[1].st;
    if (both) for (int i = 0; i < VR_PTS; i++) diff += vr_buf[0][i] != vr_buf[1][i];
    bool good[2], moved = false;
    for (int i = 0; i < 2; i++) {
        good[i] = (i == 0 || f->two) && !e[i].st && e[i].distinct >= VR_MIN_DISTINCT;
        if (i == 0 || f->two) { if (vr_prev_hash[i] && !e[i].st && vr_prev_hash[i] != e[i].hash) moved = true; if (!e[i].st) vr_prev_hash[i] = e[i].hash; }
    }
    if (moved) vr_changed++;
    if (gpu) vr_gpu_ok++;
    if (f->two && shared) vr_shared++;
    for (int i = 0; i < (f->two ? 2 : 1); i++) {
        hs_txt x; x.n = 0;
        tx_t(&x, hs.now_us()); tx_s(&x, "MUESTRA "); tx_u(&x, vr_samples); tx_s(&x, " fotograma="); tx_u(&x, f->n); tx_s(&x, f->two ? (i ? " ojo=DER" : " ojo=IZQ") : " imagen=2D");
        if (e[i].st == 1) { tx_s(&x, " ILEGIBLE, no se ha leido nada; permisos="); tx_x(&x, (uint32_t)e[i].prot); }
        else if (e[i].st == 2) tx_s(&x, " SIN LEER: tamano no valido");
        else {
            tx_s(&x, good[i] ? " CON CONTENIDO" : " UNIFORME"); tx_s(&x, " lecturas=1024 no_cero="); tx_u(&x, e[i].nonzero);
            tx_s(&x, " distintas="); tx_u(&x, e[i].distinct); tx_s(&x, " mapa="); tx_s(&x, e[i].map);
            tx_s(&x, " permisos="); tx_x(&x, (uint32_t)e[i].prot);
        }
        tx_s(&x, gpu ? " gpu=TERMINADA" : " gpu=SIN_CONFIRMAR"); tx_s(&x, " por="); tx_s(&x, who); tx_ph(&x); tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
    }
    const char *how = NULL;              // textura compartida: por que se sabe que los dos ojos tienen contenido
    if (both) {
        hs_txt x; x.n = 0;
        tx_t(&x, hs.now_us()); tx_s(&x, "COMPARACION "); tx_u(&x, vr_samples); tx_s(&x, ": ");
        if (shared) { how = vr_shared_eyes(f, &a, good, e); tx_s(&x, "los dos ojos usan la misma textura; "); tx_s(&x, how ? how : "no se puede asegurar que los dos tengan contenido"); }
        else { tx_s(&x, diff ? "ojos DISTINTOS, difieren " : "ojos IGUALES, difieren "); tx_u(&x, diff); tx_s(&x, " de 1024"); }
        tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
    }
    // Sin la etiqueta escrita por la GPU podrian ser restos de memoria: no cuenta como comprobado.
    if (!gpu) return;
    bool big[2] = { vr_big(&a), vr_big(&b) }, okey[2];
    for (int i = 0; i < 2; i++) { okey[i] = good[i] && big[i] && (!(f->two && shared) || how); if (okey[i]) vr_eye_ok[i]++; }
    if (both && okey[0] && okey[1]) {
        if (diff) vr_diff_ok++;
        vr_ok_phase = vr_phase(); vr_ok_etapa = et_name(); vr_ok_como = shared ? how : "una textura por ojo";
        __atomic_store_n(&vr_ok_at, hs.now_us(), __ATOMIC_SEQ_CST);
    }
}

// --- etiquetas ---------------------------------------------------------------------
// Pone a cero las de fotogramas ya sustituidos, solo cuando la GPU las ha escrito. all: tambien la ultima.
static void vr_release(uint64_t keep, bool all)
{
    for (int i = 0; i < 8; i++) {
        uint64_t p = vr_pend[i];
        if (!p || (p == keep && !all)) continue;
        if (!vr_can(p, 8, HS_W, NULL)) { vr_pend[i] = 0; vr_lost++; continue; }
        if (*(volatile uint64_t *)p == 0) { if (all) vr_pend[i] = 0; continue; }
        __atomic_store_n((uint64_t *)p, 0, __ATOMIC_SEQ_CST);
        vr_pend[i] = 0; vr_released++; md_freed(p);
    }
}
static void vr_track(uint64_t label)
{
    int k = -1;
    for (int i = 0; i < 8; i++) { if (vr_pend[i] == label) return; if (!vr_pend[i]) k = i; }
    if (k >= 0) vr_pend[k] = label; else vr_lost++;
}

static void vr_zones(const uint32_t *tl, const uint32_t *tr, const float *uv)
{
    vr_tex k[2]; vr_decode(tl, &k[0]); vr_decode(tr, &k[1]);
    float z[2][4]; int how = 0;
    bool ok = vr_zone2(uv, z, &how);
    bool same = k[0].addr == k[1].addr;
    hs_txt x; x.n = 0;
    tx_t(&x, hs.now_us()); tx_s(&x, same ? "ZONAS textura=COMPARTIDA" : "ZONAS textura=UNA_POR_OJO");
    if (same) tx_s(&x, k[0].slice != k[1].slice ? " capas=DISTINTAS" : " capas=MISMA");
    if (!ok) tx_s(&x, " NO_INDICADAS: el encuadre no cabe en la textura");
    else {
        for (int e = 0; e < 2; e++) {
            tx_s(&x, e ? " DER" : " IZQ"); tx_s(&x, " x="); tx_u(&x, (uint64_t)(z[e][0] * k[e].w + .5f)); tx_s(&x, ".."); tx_u(&x, (uint64_t)(z[e][1] * k[e].w + .5f));
            tx_s(&x, " y="); tx_u(&x, (uint64_t)(z[e][2] * k[e].h + .5f)); tx_s(&x, ".."); tx_u(&x, (uint64_t)(z[e][3] * k[e].h + .5f));
        }
        const float g = 0.01f;
        bool apart = z[0][1] <= z[1][0] + g || z[1][1] <= z[0][0] + g || z[0][3] <= z[1][2] + g || z[1][3] <= z[0][2] + g;
        if (same) tx_s(&x, apart ? " zonas=SEPARADAS" : " zonas=SOLAPADAS");
        tx_s(&x, how ? " lectura=escala_directa" : " lectura=tangentes");
    }
    tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
}

// sceHmdReprojectionStart(param, pose, flip_arg, opcion) y Start2dVr(param, flip_arg, opcion).
static uint64_t vr_start(bool two, uint64_t p, uint64_t pose, uint64_t flip)
{
    uint32_t n = __atomic_add_fetch(two ? &vr_starts : &vr_starts2d, 1, __ATOMIC_SEQ_CST);
    uint64_t t = hs.now_us();
    const uint64_t *q = (const uint64_t *)p;
    uint32_t need = two ? 0x60 : 0x30;
    uint64_t tl = 0, tr = 0, label = 0;
    bool ok = !(p & 7) && vr_can(p, need, VR_RD, NULL);
    if (ok) {
        tl = q[0]; tr = two ? q[1] : q[0]; label = two ? q[7] : q[4];
        ok = !(tl & 3) && !(tr & 3) && vr_can(tl, 32, VR_RD, NULL) && vr_can(tr, 32, VR_RD, NULL) && label && !(label & 7) && (!two || pose);
    }
    if (!ok) {
        if (__atomic_add_fetch(&vr_bad_param, 1, __ATOMIC_SEQ_CST) <= 3) {
            hs_txt x; x.n = 0; tx_t(&x, t); tx_s(&x, "REPROYECCION RETENIDA: parametros nulos o ilegibles, contestado 0x81110008\n"); hs.emit_now(x.b, x.n);
        }
        return VR_E_NULL;
    }
    __atomic_store_n(&vr_last_start, t, __ATOMIC_SEQ_CST);
    __atomic_store_n(&vr_live, 1, __ATOMIC_SEQ_CST);
    bool more = false;
    if (n > 3) for (uint32_t v = __atomic_load_n(&vr_show, __ATOMIC_RELAXED); v && !more; )
        more = __atomic_compare_exchange_n(&vr_show, &v, v - 1, false, __ATOMIC_RELAXED, __ATOMIC_RELAXED);
    if (n <= 3 || more) {
        hs_txt x; x.n = 0;
        tx_t(&x, t); tx_s(&x, "REPROYECCION RETENIDA (la real no se llama) "); tx_s(&x, two ? "Start" : "Start2dVr"); tx_s(&x, " #"); tx_u(&x, n);
        tx_s(&x, " flip="); tx_x(&x, (uint32_t)flip); tx_s(&x, " etiqueta="); tx_u(&x, vr_can(label, 8, VR_RD, NULL) ? *(volatile uint64_t *)label : 999);
        tx_s(&x, tl == tr ? " descriptores=MISMO" : " descriptores=DOS");
        if (two) {
            const uint32_t *w = (const uint32_t *)p;
            for (int e = 0; e < 2; e++) { tx_s(&x, e ? " uv_der=" : " uv_izq="); for (int i = 0; i < 4; i++) { if (i) tx_c(&x, ','); tx_f(&x, w[6 + e * 4 + i]); } }
            tx_s(&x, " latencia_us="); tx_u(&x, w[16]);
            if (vr_can(pose, 28, VR_RD, NULL)) { const uint32_t *s = (const uint32_t *)pose; tx_s(&x, " pose="); for (int i = 0; i < 7; i++) { if (i) tx_c(&x, ','); tx_f(&x, s[i]); } }
        }
        tx_ph(&x); tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
        for (int e = 0; e < (two ? 2 : 1); e++) vr_tx_tex(e, n, (const uint32_t *)(e ? tr : tl));
        if (two) vr_zones((const uint32_t *)tl, (const uint32_t *)tr, (const float *)(p + 24));
    }
    if (!vr_lock()) return 0;
    // El fotograma anterior aun no se ha devuelto al juego: sus texturas siguen quietas y terminadas.
    if (vr_cur.n && (vr_samples < 3 || vr_urgent || hs_since(t, vr_last_sample) >= VR_GAP_US)) vr_sample("juego");
    bool big = vr_tex_watch(n, two, (const uint32_t *)tl, (const uint32_t *)tr);
    { vr_tex a, b; vr_decode((const uint32_t *)tl, &a); vr_decode((const uint32_t *)tr, &b); 
#ifdef CADENA
      // Cargas: el juego entrega una sola imagen plana. n empieza de cero en cada tipo de entrega: a la Quest va la suma, que siempre crece.
      bool flat = cad_is_flat(two, &a); uint32_t all = vr_starts + vr_starts2d;
      if (cad_flat_on() && !flat) md_quit();                 // se acabo la carga: nadie sigue leyendo esa imagen
      if (!flat || !cad_flat_on()) md_frame(t, big, n, label, &a, &b);
      cad_lab = label;
      if (flat) cad_flat_frame(t, all, &a, ((const uint32_t *)tl)[3]);
      else cad_frame(t, all, big && two, &a, &b, (const float *)(p + 24), two && vr_can(pose, 28, VR_RD, NULL) ? (const float *)pose : NULL, ((const uint32_t *)tl)[3]);
#else
      md_frame(t, big, n, label, &a, &b); if (big) gj_frame(t);
#endif
    }
    vr_track(label);
    vr_release(label, false);
    for (int i = 0; i < 8; i++) { vr_cur.t[0][i] = ((const uint32_t *)tl)[i]; vr_cur.t[1][i] = ((const uint32_t *)tr)[i]; }
    for (int i = 0; i < 8; i++) vr_cur.uv[i] = two ? ((const float *)(p + 24))[i] : 0.f;
    vr_cur.label = label; vr_cur.at = t; vr_cur.n = n; vr_cur.two = two; vr_cur.sampled = false;
    vr_unlock();
    return 0;
}
// sceHmdReprojectionStop y Finalize: antes de la real.
static void vr_stop(bool final)
{
    md_quit(); cad_forget();
    if (vr_lock()) { vr_release(0, true); vr_cur.n = 0; vr_unlock(); }
    if (final) __atomic_store_n(&vr_eq, 0, __ATOMIC_SEQ_CST);
    __atomic_store_n(&vr_live, 0, __ATOMIC_SEQ_CST);
}
// Tras la real. Cola de avisos que registro el juego.
static void vr_event_set(uint64_t eq, uint64_t id)
{
    __atomic_store_n(&vr_ev_id, (int32_t)id, __ATOMIC_SEQ_CST);
    __atomic_store_n(&vr_eq_at, hs.now_us(), __ATOMIC_SEQ_CST);
    __atomic_store_n(&vr_eq, eq, __ATOMIC_SEQ_CST);
    __atomic_store_n(&vr_live, 1, __ATOMIC_SEQ_CST);
}

// --- hilo de observacion -------------------------------------------------------------
static bool vr_busy(void) { return vr_live || vr_port >= 0; }
static void vr_life(uint64_t t);
// true una vez por imagen real de la TV. Si no se puede saber, reloj de 59,94 Hz.
static bool vr_by_clock;
static bool vr_pace(uint64_t t)
{
    static uint64_t last, seen, next;
    uint64_t c = vr_vblank(vr_port);
    if (c && c != last) { last = c; seen = t; vr_by_clock = false; return true; }
    if (c && t - seen < 100000) return false;
    if (t < next) return false;
    next = t + 16683; vr_by_clock = true;
    return true;
}
// Ficcion en marcha: 2 s de verdad sin fotogramas. Una vez empezado sigue hasta el final: el juego necesita un aviso
// por fotograma. Tambien con los ojos ya comprobados, porque la VR continua hasta acabar los tramos.
#ifdef PARTIDA
static uint32_t vr_stalls;
static void vr_say(uint64_t t, const char *s, uint32_t n) { if (vr_stalls > 100) return; hs_txt x; x.n = 0; tx_t(&x, t); tx_s(&x, s); tx_s(&x, " n="); tx_u(&x, n); tx_s(&x, " fotogramas="); tx_u(&x, vr_starts); tx_s(&x, " en_2d="); tx_u(&x, vr_starts2d); tx_c(&x, '\n'); hs.emit_now(x.b, x.n); }
#endif
static void vr_nudge(uint64_t t)
{
    if (!vr_live || !vr_eq || !hs.wake || vr_wake_err) return;
    uint64_t from = vr_last_start > vr_eq_at ? vr_last_start : vr_eq_at;
    bool first = !vr_mark_at;
#ifdef PARTIDA
    // Una partida tiene cargas largas sin fotogramas. Se avisa mientras dura el paron y se deja al volver el ritmo propio del juego;
    // si se para otra vez a los pocos segundos de dejarlo, es que necesita el aviso en cada fotograma: ya no se deja.
    static bool on, stick; static uint32_t n0; static uint64_t off; uint32_t n = vr_starts + vr_starts2d;
    if (on && !stick && n - n0 >= 30 && hs_since(t, vr_last_start) < 100000) { on = false; off = t; vr_say(t, "AVISOS: el juego sigue solo; se dejan de enviar", vr_nudges); }
    if (!on) {
        if (hs_since(t, from) < VR_STUCK_US) return;
        stick = off && hs_since(t, off) < 6000000; on = true; n0 = n; vr_stalls++;
        vr_say(t, stick ? "AVISOS: otra vez parado; quedan fijos" : "AVISOS: 2 s sin fotogramas (carga?); se envian, paron", vr_stalls);
    }
#endif
    if (first && hs_since(t, from) < VR_STUCK_US) return;
    if (!vr_pace(t)) return;
    if (first) {
        vr_mark_starts = vr_starts + vr_starts2d; vr_mark_samples = vr_samples;
        vr_mark_calls();
        hs_txt x; x.n = 0; tx_t(&x, t);
        tx_s(&x, "MARCA ======== PRIMER AVISO ENVIADO ======== antes, sin intervenir: fotogramas="); tx_u(&x, vr_mark_starts);
        tx_s(&x, " muestras="); tx_u(&x, vr_mark_samples); tx_s(&x, " parado_ms="); tx_u(&x, hs_since(t, from) / 1000);
        tx_s(&x, vr_by_clock ? " ritmo=RELOJ" : " ritmo=TV"); tx_s(&x, ". Lo que sigue puede estar provocado por el aviso\n"); hs.emit_now(x.b, x.n);
        vr_show = 3;
        __atomic_store_n(&vr_mark_at, t, __ATOMIC_SEQ_CST);
    }
    int32_t r = hs.wake(vr_eq, vr_ev_id);
    vr_nudges++;
    if (first || r < 0) { hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "AVISO "); tx_u(&x, vr_nudges); tx_s(&x, " -> "); tx_x(&x, (uint32_t)r); tx_s(&x, r < 0 ? " ERROR: no se envian mas\n" : "\n"); hs.emit_now(x.b, x.n); }
    if (r < 0) vr_wake_err = (uint32_t)r;
}
static void vr_tick(void)
{
    uint64_t t = hs.now_us();
    if (vr_busy() || vr_cur.n) {
        if (vr_lock()) {
            if (vr_cur.n && !vr_cur.sampled && vr_urgent && vr_can(vr_cur.label, 8, VR_RD, NULL) && *(volatile uint64_t *)vr_cur.label) vr_sample("observador");
            if (vr_cur.n && !vr_cur.sampled && hs_since(t, vr_cur.at) >= VR_IDLE_US && hs_since(t, vr_last_sample) >= VR_IDLE_US) vr_sample("observador");
            vr_release(vr_cur.n ? vr_cur.label : 0, false);
            vr_unlock();
        }
    }
    vr_life(t);
    gj_tick(t);
    md_tick(t);
    cad_tick(t);
    if (hs_faking()) {
        uint32_t why = md_done(t) ? 3 : vr_cam_over ? 2 : cad_exit_n >= 3 ? 5 : cad_gone(t) ? 6 : 0, z = 0;
        if (why && __atomic_compare_exchange_n(&hs_stopped, &z, why, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) {
            hs_fake_stop();
            hs_txt x; x.n = 0; tx_t(&x, t);
            tx_s(&x, why == 3 ? "OBJETIVO: todos los tramos completados; se deja de fingir\n" : why == 5 ? "SALIDA pedida desde la Quest; se deja de fingir\n" : why == 6 ? "SALIDA: demasiado tiempo sin senal de la Quest; se deja de fingir\n" : "TOPE: demasiadas aperturas de camara; se deja de fingir\n");
            hs.emit_now(x.b, x.n);
        } else if (!why) { vr_nudge(t); }
        return;
    }
    // Salida. La ficcion ha terminado y el juego sigue en VR sin entregar fotogramas: puede estar esperando el
    // aviso de inicio que la reproyeccion real no da. Se le despierta para que vea que ya no hay visor.
    static uint64_t since;
    if (!hs_fake_ever || !vr_live || !vr_eq || !hs.wake || vr_wakes >= VR_WAKES || vr_wake_err) { since = 0; return; }
    if (!since) { since = t; return; }
    if (hs_since(t, since) < VR_STUCK_US || hs_since(t, vr_last_start) < VR_STUCK_US || !vr_pace(t)) return;
    int32_t r = hs.wake(vr_eq, vr_ev_id);
    if (vr_wakes++ == 0 || r < 0) {
        hs_txt x; x.n = 0; tx_t(&x, t); tx_s(&x, "SALIDA: 2 s sin fotogramas; aviso de desbloqueo a la cola del juego -> "); tx_x(&x, (uint32_t)r); tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
    }
    if (r < 0) vr_wake_err = (uint32_t)r;
}
static void vr_calls_summary(void);
static void vr_summary(void)
{
    mw_s("    modo_vr_retenido="); mw_u(vr_held); mw_s(" aceptado="); mw_u(vr_accepted); mw_s(" rechazado="); mw_u(vr_refused);
    mw_s(" otros_retenidos="); mw_u(vr_others); mw_s(" vueltas_a_normal="); mw_u(vr_leaves); mw_s(" resolucion_fingida="); mw_u(vr_res_fakes);
    mw_s(" sigue_en_vr="); mw_s(vr_busy() ? "SI" : "NO"); mw_c('\n');
    mw_s("    reproyeccion_retenida="); mw_u(vr_starts); mw_s(" en_2d="); mw_u(vr_starts2d); mw_s(" parametros_malos="); mw_u(vr_bad_param);
    mw_s(" etiquetas_liberadas="); mw_u(vr_released); mw_s(" perdidas="); mw_u(vr_lost); mw_s(" sin_cerrojo="); mw_u(vr_nosync);
    mw_s(" avisos_de_salida="); mw_u(vr_wakes); mw_s(" camaras="); mw_u(vr_cams); mw_c('\n');
    mw_s("    muestras="); mw_u(vr_samples); mw_s(" con_contenido_izq="); mw_u(vr_eye_ok[0]); mw_s(" con_contenido_der="); mw_u(vr_eye_ok[1]);
    mw_s(" ojos_distintos="); mw_u(vr_diff_ok); mw_s(" misma_textura="); mw_u(vr_shared); mw_s(" cambian="); mw_u(vr_changed); mw_s(" gpu_terminada="); mw_u(vr_gpu_ok); mw_c('\n');
    mw_s("    aviso_durante_la_ficcion="); mw_s(vr_mark_at ? "SI" : "NO"); mw_s(" avisos="); mw_u(vr_nudges);
    mw_s(" ritmo="); mw_s(!vr_mark_at ? "-" : vr_by_clock ? "RELOJ" : "TV");
    mw_s(" fotogramas_antes="); mw_u(vr_mark_at ? vr_mark_starts : vr_starts + vr_starts2d); mw_s(" fotogramas_despues="); mw_u(vr_mark_at ? vr_starts + vr_starts2d - vr_mark_starts : 0);
    mw_s(" muestras_antes="); mw_u(vr_mark_at ? vr_mark_samples : vr_samples); mw_s(" muestras_despues="); mw_u(vr_mark_at ? vr_samples - vr_mark_samples : 0);
    mw_s(" contenido_comprobado_en="); mw_s(vr_ok_at ? vr_ok_phase : "-"); mw_c('\n');
    mw_s("    tamano_real="); mw_u(vr_real_n); mw_s(" pequenas="); mw_u(vr_small_n); mw_s(" cambios_de_textura="); mw_u(vr_tex_changes); mw_s(" como="); mw_s(vr_ok_como); mw_c('\n');
    vr_calls_summary();
    mw_s("    ojos="); mw_s(!hs_fake_ever ? "SIN_FINGIR" : !vr_accepted ? "NO_VALIDA" : vr_ok_at ? "EXITO" : vr_starts || vr_starts2d ? "AVANCE_PARCIAL" : "SIN_AVANCE"); mw_c('\n');
}
