// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// farpoint_izq.h: la mano izquierda suelta (fp-0.4). Lo incluye farpoint_mando.h.
// El personaje del juego ya sabe soltar y agarrar el arma con la izquierda, pero con el DualShock nadie se lo pide. Aqui se le pide, con sus mismas funciones y en su mismo hilo:
//   - lejos del punto de agarre: la mano se sujeta al origen de los mandos y se coloca donde esta el mando izquierdo de la Quest;
//   - dentro de la zona (pequena, con margen al salir): se le dice al juego que agarre, y el arma apunta con las dos manos.
// fp-0.5: el juego ordena agarrar el arma en cada imagen (FP_04). Sus ordenes con nombre (AttachLeftHand, DetachLeftHand) guardan un puntero a su funcion: pasa por el nuestro,
// que no hace nada mientras la mano esta suelta y llama a la de siempre en los demas casos. Ademas se coloca en cada imagen, sin rendirse.
// fp-0.6: el brazo. Con la mano suelta, el juego pregunta (IsDetachedLeftHand) y, al saber que lo esta, deja de llevar el brazo hasta ella. Mientras la llevamos se le contesta que no.
// fp-0.7: ademas lleva el brazo al agarre del arma (GetLeftWristTransform), no a la mano: se le da el sitio de la mano. El giro de la muneca (GetLeftWristOrientation) se calcula como con la mano en el arma.
// fp-0.8: el juego esconde el brazo si el arma se aleja del hombro izquierdo mas de un limite (GetWeaponShoulderCurrentDistance y ...BreakingDistance), aunque la mano no este ahi. Con el mando izquierdo en uso, nunca pasa del limite.
// (FP_08: Farpoint no llega a preguntarlo; la regla de verdad es la de iz_reach.)
// Y con el gatillo frontal izquierdo apretado, la mano no suelta el arma aunque el mando se aleje; al soltarlo, vuelve a mandar la distancia.
// fp-0.9: la regla que esconde el brazo esta en su animacion: lo suelta (y con el, la mano del arma) si la muneca pasa de 52 cm del hombro o queda a la izquierda del arma. Mientras se usa el mando izquierdo se
// anula la del lado y la muneca que se le contesta nunca pasa de 51 cm; con el DualShock vuelven sus valores. Los 52 cm no se tocan: tambien mandan en el brazo derecho.
// fp-0.10: el codo. El juego dobla los dos codos segun el giro del mando derecho (las dos manos van en el arma). Con la izquierda suelta, el suyo se calcula con la misma cuenta y el giro del mando izquierdo.
// No se escribe ningun archivo ni el codigo del juego. El personaje lleva un puntero a su lista de funciones: se le pone una copia nuestra de la lista con una sola cambiada, la de cada imagen
// (llama primero a la del juego). Direcciones de CUSA04508 1.00: si la huella de una sola funcion no coincide, no se hace nada y la mano queda como siempre.
// fp-0.11: la mano derecha en la capsula. Alli el juego cuelga la pistola en un soporte y deja la mano derecha en el cuerpo, sin mover. Mientras cuelgue, se sujeta al mando derecho en la misma postura
// en que llevaria esa pistola; cuando la pistola llega al mando, el juego la recoge y sigue como siempre. Mientras tanto, la izquierda no puede agarrar un arma que no esta en la mano.
// Ejes: la Quest usa x derecha, y arriba, z atras, en metros; el juego x delante, y derecha, z arriba, en cm. Sitio (-z, x, y); giro (z, -x, -y, w).
#pragma once
#define SYSV __attribute__((sysv_abi))
typedef struct { float x, y, z; } iz_v3;
typedef struct { float q[4], p[4], s[4]; } __attribute__((aligned(16))) iz_tf;
enum { IZ_TICK, IZ_GRAB, IZ_DROP, IZ_ATTACH, IZ_PLACE, IZ_TOROT, IZ_TOQUAT, IZ_NAME, IZ_RGRAB, IZ_RDROP, IZ_NF };
#ifndef CAD_TEST
const
#endif
static struct { uint32_t at, sum; } iz_f[IZ_NF] = { { 0x15de90, 0x339a17b2 }, { 0x15b420, 0x0a7e65a7 }, { 0x162600, 0x7357a638 }, { 0x1a7cc70, 0xd7ff69fb }, { 0x1a80910, 0x9b8e1780 }, { 0x3db630, 0xc7691b86 }, { 0x3dbca0, 0x9deaf42b }, { 0x50b3f0, 0xc4340db3 }, { 0x15b6b0, 0xd339ba85 }, { 0x162640, 0x928d7e33 } };
#define IZ_ENGINE 0x4b4b168u      // puntero al motor
#define IZ_VT     0x44c7580u      // lista de funciones del personaje, con sus 2 palabras de cabecera
#define IZ_VT_N   290
#define IZ_VT_T   (2 + 0x3e8 / 8) // la de cada imagen
#define IZ_ORD_N  9
static const uint32_t iz_ord[IZ_ORD_N][2] = { { 0x4769600, 0x1b1b80 }, { 0x4769640, 0x1b1d90 }, { 0x4769790, 0x1b2f10 }, { 0x47696f8, 0x1b2700 }, { 0x47696f0, 0x1b2650 }, { 0x4769770, 0x1b2d90 }, { 0x4769768, 0x1b2d60 }, { 0x4769608, 0x1b1ba0 }, { 0x4769648, 0x1b1db0 } };      // donde guarda el juego cada orden, y su funcion
#define IZ_ORD_F  0xb0            // sitio del puntero dentro de la orden; detras, un desplazamiento que debe ser 0. La direccion tiene que ser par: impar significa otra cosa para el juego
#define IZ_KEEP   0x4b2afdcu      // las reglas con las que el juego suelta la mano
typedef void (SYSV *iz_tick_fn)(void *, float);
typedef void (SYSV *iz_one_fn)(void *);
typedef bool (SYSV *iz_attach_fn)(void *, void *, const void *, uint64_t);
typedef void (SYSV *iz_place_fn)(void *, iz_v3, iz_v3, int, void *, int);
typedef iz_v3 (SYSV *iz_torot_fn)(const float *);
typedef void *(SYSV *iz_toquat_fn)(float *, const iz_v3 *);
typedef void (SYSV *iz_name_fn)(uint64_t *, const char *, int);
typedef void *(SYSV *iz_mesh_fn)(void *);
typedef void (SYSV *iz_sock_fn)(iz_tf *, void *, uint64_t, int);

// --- ajustes: manoizq=puesta,entrar,salir,delante,derecha,arriba,cabeceo,giro,vuelco,brazo,derecha (cm y grados; brazo=1: sigue a la mano suelta; derecha=1: libre en la capsula) ---
// La postura de la mano respecto al mando es la que tiene sobre el arma (FP_05), con el sitio acortado: el de la Quest se sigue mas cerca de la palma.
#define IZ_CFG 11
static int32_t iz_c[IZ_CFG] = { 1, 10, 15, -10, -3, 1, 0, 25, -25, 1, 1 };
static __attribute__((unused)) void iz_cfg(const char *s)      // lo que falte o se salga queda como estaba
{
    static const int32_t lo[IZ_CFG] = { 0, 3, 4, -40, -40, -40, -180, -180, -180, 0, 0 }, hi[IZ_CFG] = { 1, 40, 60, 40, 40, 40, 180, 180, 180, 1, 1 };
    for (int i = 0; i < IZ_CFG; i++) { int32_t v = 0, g = 1; bool any = false; if (*s == '-') { g = -1; s++; } while (*s >= '0' && *s <= '9' && v < 10000) { v = v * 10 + (*s++ - '0'); any = true; } v *= g; if (any && v >= lo[i] && v <= hi[i]) iz_c[i] = v; if (*s != ',') break; s++; }
    if (iz_c[2] <= iz_c[1]) iz_c[2] = iz_c[1] + 3;
}
// --- cuentas ---
static float iz_sqrt(float x) { return x > 0 ? _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(x))) : 0.f; }
static float iz_abs(float x) { return x < 0 ? -x : x; }
static void iz_mul(const float *a, const float *b, float *o)
{
    float x = a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], y = a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0], z = a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], w = a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2];
    o[0] = x; o[1] = y; o[2] = z; o[3] = w;
}
static void iz_inv(const float *q, float *o) { o[0] = -q[0]; o[1] = -q[1]; o[2] = -q[2]; o[3] = q[3]; }
static bool iz_unit(float *q) { float s = q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]; if (!(s > 1e-6f && s < 1e6f)) return false; s = 1.f / iz_sqrt(s); for (int i = 0; i < 4; i++) q[i] *= s; return true; }
static void iz_turn(const float *q, const float *v, float *o)
{
    float x = q[0], y = q[1], z = q[2], w = q[3], a = 2 * (y * v[2] - z * v[1]), b = 2 * (z * v[0] - x * v[2]), c = 2 * (x * v[1] - y * v[0]);
    float r0 = v[0] + w * a + y * c - z * b, r1 = v[1] + w * b + z * a - x * c, r2 = v[2] + w * c + x * b - y * a; o[0] = r0; o[1] = r1; o[2] = r2;
}
static float iz_len(const float *v) { return iz_sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }
static void iz_ue_p(const float *p, float *o) { float x = p[0], y = p[1], z = p[2]; o[0] = -100 * z; o[1] = 100 * x; o[2] = 100 * y; }
static void iz_ue_q(const float *q, float *o) { float x = q[0], y = q[1], z = q[2], w = q[3]; o[0] = z; o[1] = -x; o[2] = -y; o[3] = w; }
static bool iz_sane(const float *v, int n, float top) { for (int i = 0; i < n; i++) if (!(v[i] > -top && v[i] < top)) return false; return true; }

// --- lado del seguimiento: decide si se agarra y gira el arma ---
typedef struct { float gp[3], gq[4], lp[3], lq[4]; uint64_t t; uint32_t st; bool r; } iz_snap;      // arma entregada, mando izquierdo (ejes de la Quest) y estado
enum { IZ_NONE, IZ_FREE, IZ_HOLD };
static iz_snap iz_s; static volatile uint32_t iz_lk, iz_glk; static float iz_g[3]; static volatile uint32_t iz_gok;      // iz_g: punto de agarre visto desde el arma, en metros y ejes de la Quest
static volatile uint32_t iz_on, iz_grabs, iz_drops, iz_takes, iz_backs, iz_ticks, iz_frees, iz_retry, iz_ign, iz_in, iz_out, iz_us, iz_usmax, iz_nord, iz_asks, iz_noes, iz_wrist, iz_lost, iz_moved, iz_bent, iz_far, iz_kept, iz_locks, iz_nanim, iz_short, iz_noside, iz_held, iz_hid; static float iz_long; static float iz_dist, iz_lim; static bool iz_led;      // arma-hombro y su limite, en cm; el mando izquierdo esta en uso (suelto o agarrando)
static volatile uint32_t iz_armed, iz_rtakes, iz_rfrees, iz_rbacks, iz_rign, iz_rfix, iz_rbad; static bool iz_rmine, iz_rack;      // la derecha la llevamos nosotros; el arma cuelga del soporte (hasta que vuelva al mando)
static float iz_near = 9.f;                  // lo mas cerca que ha estado, en metros (registro)
static bool iz_grip(float *g)
{
    for (int i = 0; i < 100; i++) { uint32_t a = __atomic_load_n(&iz_glk, __ATOMIC_SEQ_CST); if (a & 1) continue; for (int k = 0; k < 3; k++) g[k] = iz_g[k]; uint32_t ok = iz_gok; __atomic_thread_fence(__ATOMIC_SEQ_CST); if (a == __atomic_load_n(&iz_glk, __ATOMIC_SEQ_CST)) return ok != 0; }
    return false;
}
static void iz_grip_set(const float *g, bool ok) { __atomic_add_fetch(&iz_glk, 1, __ATOMIC_SEQ_CST); if (g) for (int k = 0; k < 3; k++) iz_g[k] = g[k]; iz_gok = ok; __atomic_add_fetch(&iz_glk, 1, __ATOMIC_SEQ_CST); }
static bool iz_arc(const float *a, const float *b, float *s)      // giro mas corto de a hacia b. false: mas de 60 grados o demasiado cerca
{
    float la = iz_len(a), lb = iz_len(b); if (la < .08f || lb < .08f) return false;
    float k = 1.f / (la * lb), d = (a[0] * b[0] + a[1] * b[1] + a[2] * b[2]) * k; if (!(d > .5f)) return false;
    s[0] = (a[1] * b[2] - a[2] * b[1]) * k; s[1] = (a[2] * b[0] - a[0] * b[2]) * k; s[2] = (a[0] * b[1] - a[1] * b[0]) * k; s[3] = 1.f + d; return iz_unit(s);
}
// Una vez por cada pregunta del juego por el arma. h: la cabeza; p, q: sitio y giro del arma (q sale girado si se agarra con las dos manos).
static void iz_step(uint64_t t, const float *h, const float *p, float *q, bool right)
{
    static uint32_t st; static bool sq, lock, lost; static uint64_t seen, was; static float ul[3], ql[4], d0[3], s[4] = { 0, 0, 0, 1 }, w;
    static volatile uint32_t busy; if (__atomic_exchange_n(&busy, 1, __ATOMIC_ACQUIRE)) return;
    uint64_t dt = was ? hs_since(t, was) : 0; was = t; float a[4], u[3], g[3]; bool on = right && __atomic_load_n(&iz_on, __ATOMIC_ACQUIRE);
    if (on && hd_get(t, 1, a, u)) { seen = t; for (int i = 0; i < 4; i++) ql[i] = a[i]; for (int i = 0; i < 3; i++) ul[i] = u[i]; }
    sq = hd_squeeze(t, sq); if (!sq || !on) lock = false;
    bool left = on && seen && hs_since(t, seen) < 500000, grip = left && iz_grip(g); uint32_t old = st; float lp[3], pal[3], lev[3], d = 0;
    if (!left) st = IZ_NONE;
    else {
        const float off[3] = { .01f * (float)iz_c[4], .01f * (float)iz_c[5], -.01f * (float)iz_c[3] };
        for (int i = 0; i < 3; i++) lp[i] = h[i] + ul[i];
        iz_turn(ql, off, pal); for (int i = 0; i < 3; i++) { lev[i] = lp[i] - p[i]; pal[i] += lev[i]; }      // la mano y su mando, vistos desde el derecho
        if (!grip) st = IZ_FREE;
        else {
            float r[3], e[3]; iz_turn(q, g, r); for (int i = 0; i < 3; i++) e[i] = pal[i] - r[i];
            d = iz_len(e); if (d < iz_near) iz_near = d;
            if (lock) st = IZ_HOLD;
            else if (st != IZ_HOLD && d < .01f * (float)iz_c[sq ? 2 : 1] && iz_len(lev) >= .08f) { float n[4]; st = IZ_HOLD; iz_inv(q, n); iz_turn(n, lev, d0); w = 1; lost = false; }
            else if (st != IZ_HOLD || d > .01f * (float)iz_c[2]) st = IZ_FREE;
        }
        if (st == IZ_HOLD) { float r[3]; iz_turn(q, d0, r); if (sq && !lock) { lock = true; iz_locks++; }
            float z[4]; if (!iz_arc(r, lev, z)) { if (lock) lost = true; else st = IZ_FREE; }      // apretado: el arma se queda como estaba hasta que la postura vuelva a tener sentido
            else if (!lost) for (int i = 0; i < 4; i++) s[i] = z[i];
            else { float c = 0; for (int i = 0; i < 4; i++) c += s[i] * z[i]; if (c < 0) for (int i = 0; i < 4; i++) z[i] = -z[i]; for (int i = 0; i < 4; i++) s[i] += (z[i] - s[i]) * .2f; iz_unit(s); lost = iz_abs(c) < .9998f; }      // y vuelve poco a poco
            w = 1;
        }
    }
    if (st != old) { if (st == IZ_HOLD) iz_grabs++; if (old == IZ_HOLD) iz_drops++; }
    if (st != IZ_HOLD && w > 0) { w -= (float)dt / 150000.f; if (w < 0) w = 0; }      // al soltar, el arma vuelve a la mano derecha en 150 ms, sin salto
    if (w > 0) { float k[4] = { s[0] * w, s[1] * w, s[2] * w, 1.f + (s[3] - 1.f) * w }; if (iz_unit(k)) { iz_mul(k, q, a); if (iz_unit(a)) for (int i = 0; i < 4; i++) q[i] = a[i]; } }
    __atomic_add_fetch(&iz_lk, 1, __ATOMIC_SEQ_CST);
    for (int i = 0; i < 3; i++) { iz_s.gp[i] = p[i]; iz_s.lp[i] = left ? lp[i] : 0; }
    for (int i = 0; i < 4; i++) { iz_s.gq[i] = q[i]; iz_s.lq[i] = ql[i]; }
    iz_s.t = t; iz_s.st = st; iz_s.r = right; __atomic_add_fetch(&iz_lk, 1, __ATOMIC_SEQ_CST); __atomic_store_n(&busy, 0, __ATOMIC_RELEASE);
}
static bool iz_get(iz_snap *o)
{
    for (int i = 0; i < 100; i++) { uint32_t a = __atomic_load_n(&iz_lk, __ATOMIC_SEQ_CST); if (a & 1) continue; *o = iz_s; __atomic_thread_fence(__ATOMIC_SEQ_CST); if (a == __atomic_load_n(&iz_lk, __ATOMIC_SEQ_CST)) return true; }
    return false;
}

// --- lado del juego: en su hilo, despues de su propia funcion de cada imagen ---
#define IZ_P(o, d) (*(void **)((char *)(o) + (d)))
#define IZ_FN(T, k) ((T)(void *)(hs_code_base + iz_f[k].at))
static uint64_t iz_real, iz_vt[IZ_VT_N] __attribute__((aligned(16)));
static void iz_f3(hs_txt *x, const float *v, int n) { for (int i = 0; i < n; i++) { float a = v[i] * 100; tx_c(x, i ? ',' : ' '); if (!(a > -1e8f && a < 1e8f)) { tx_c(x, '?'); continue; } if (a < 0) { tx_c(x, '-'); a = -a; } uint32_t k = (uint32_t)(a + .5f); tx_u(x, k / 100); tx_c(x, '.'); tx_c(x, (char)('0' + k / 10 % 10)); tx_c(x, (char)('0' + k % 10)); } }
// Las lineas se guardan y las escribe el hilo de observacion: en el del juego, cada escritura en disco costaba hasta 29 ms (FP_05b).
#define IZ_Q 64
static struct { hs_txt x; volatile uint32_t full; } iz_q[IZ_Q]; static volatile uint32_t iz_qw, iz_qr;
static void iz_put(const hs_txt *x)
{
    uint32_t n = __atomic_load_n(&iz_qw, __ATOMIC_RELAXED);
    do if (n - __atomic_load_n(&iz_qr, __ATOMIC_ACQUIRE) >= IZ_Q) { iz_lost++; return; } while (!__atomic_compare_exchange_n(&iz_qw, &n, n + 1, false, __ATOMIC_ACQ_REL, __ATOMIC_RELAXED));
    hs_txt *o = &iz_q[n % IZ_Q].x; size_t m = x->n < sizeof o->b ? x->n : sizeof o->b; for (size_t i = 0; i < m; i++) ((volatile char *)o->b)[i] = x->b[i]; o->n = m; __atomic_store_n(&iz_q[n % IZ_Q].full, 1, __ATOMIC_RELEASE);
}
static void iz_drain(void)      // un solo hilo a la vez
{
    static volatile uint32_t busy; if (__atomic_exchange_n(&busy, 1, __ATOMIC_ACQUIRE)) return;
    for (uint32_t n = iz_qr; __atomic_load_n(&iz_q[n % IZ_Q].full, __ATOMIC_ACQUIRE); ) { hs.emit_now(iz_q[n % IZ_Q].x.b, iz_q[n % IZ_Q].x.n); __atomic_store_n(&iz_q[n % IZ_Q].full, 0, __ATOMIC_RELEASE); __atomic_store_n(&iz_qr, ++n, __ATOMIC_RELEASE); }
    __atomic_store_n(&busy, 0, __ATOMIC_RELEASE);
}
static void iz_note(const char *s, const char *n1, const float *v1, int c1, const char *n2, const float *v2, int c2)
{
    static uint32_t lines; if (lines++ > 300) return;
    hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "MANO IZQ "); tx_s(&x, s); if (n1) tx_s(&x, n1); if (v1) iz_f3(&x, v1, c1); if (v2) { tx_s(&x, n2); iz_f3(&x, v2, c2); } tx_c(&x, '\n'); iz_put(&x);
}
static uint64_t iz_sk; static bool iz_mine; static void *iz_who, *iz_was;      // la mano la llevamos nosotros; de que personaje; a que estaba sujeta antes de la funcion del juego
// Para el registro, cada 2 segundos: cuanto se separa la muneca del brazo (cuerpo) de la de la mano, vista desde el mando derecho, y lo que mide el brazo de hombro a codo y de codo a muneca.
static void iz_arm(uint64_t t, char *c, char *hand, char *mc, bool ours)
{
    static uint64_t told, wrist; static bool was; char *body = IZ_P(c, 0x3f8); if (!body || !IZ_P(body, 0) || !IZ_P(hand, 0) || (told && hs_since(t, told) < (was == ours ? 2000000u : 300000u))) return;
    told = t; was = ours; if (!wrist) IZ_FN(iz_name_fn, IZ_NAME)(&wrist, "LeftWrist", 1);
    iz_sock_fn f = (iz_sock_fn)IZ_P(IZ_P(body, 0), 0x3b8); iz_tf h, w, e, s; ((iz_sock_fn)IZ_P(IZ_P(hand, 0), 0x3b8))(&h, hand, wrist, 0); f(&w, body, wrist, 0); f(&e, body, *(uint64_t *)(c + 0xa20), 0); f(&s, body, *(uint64_t *)(c + 0xa10), 0);
    float n[4], d[3], a[3], b[3]; iz_inv((const float *)(mc + 0x190), n); for (int i = 0; i < 3; i++) { d[i] = w.p[i] - h.p[i]; a[i] = e.p[i] - s.p[i]; b[i] = w.p[i] - e.p[i]; }
    iz_turn(n, d, d); const float l[5] = { iz_len(d), iz_len(a), iz_len(b), iz_dist, iz_lim }; iz_note(ours ? "brazo, con la mano suelta:" : "brazo, con la mano en su sitio:", " separado_cm", d, 3, " distancia_y_largos_cm", l, 5);
}
// La mano derecha, solo mientras el arma cuelga del soporte de la capsula. El juego lo dice con su senal "sin armas" y con a que esta sujeta el arma.
#define IZ_NOGUN 0xa71            // "sin armas", en el personaje
static void iz_rback(char *c, char *hand, char *mc, bool gun)      // gun: al arma; si no, al cuerpo, como la tenia el juego
{
    iz_rmine = false; iz_rbacks++; if (gun) IZ_FN(iz_one_fn, IZ_RGRAB)(c);
    if (IZ_P(hand, 0xf0) == (void *)mc) { gun = false; IZ_FN(iz_one_fn, IZ_RDROP)(c); }
    iz_note(gun ? "derecha: vuelve al arma" : "derecha: vuelve al cuerpo", NULL, NULL, 0, NULL, NULL, 0);
}
#define IZ_RAY 0x5a8              // en el arma: cuantas veces se ha pedido el rayo del menu (0 o menos: apagado)
static void iz_menu(char *gun)      // fp-0.12: al cambiar el rayo o apretar un R2, una linea. No toca nada
{
    static void *g; static int32_t ray; static uint32_t q, d, lines; const uint32_t nq = hd_r2q, nd = hd_r2d; const int32_t r = gun ? *(const int32_t *)(gun + IZ_RAY) : 0;
    if (gun == g && r == ray && nq == q && nd == d) return;
    const char *s = nq != q ? "menu: R2 en la Quest;" : nd != d ? "menu: R2 en el DualShock;" : gun != g ? "menu: otra arma;" : "menu: cambia el rayo;"; g = gun; ray = r; q = nq; d = nd; if (lines++ >= 80) return;
    const float v[3] = { (float)r, (float)nq, (float)nd };
    iz_note(s, " rayo,veces_quest,veces_dualshock", v, 3, NULL, NULL, 0);
}
// fp-0.13: la animacion de la derecha suelta (Player_Lefty_RightHand_idle) trae la muneca girada 180 grados respecto a la de sujetar armas; la izquierda no. Se mira en cada imagen como viene.
static bool iz_rturned(char *hand)      // true: viene del reves. Si no se puede medir, tambien: es la que usa el juego con la mano suelta
{
    static uint64_t wrist; static int was = -1; static uint32_t lines; if (!wrist) IZ_FN(iz_name_fn, IZ_NAME)(&wrist, "RightWrist", 1);
    void *vt = IZ_P(hand, 0); if (!vt) return true;
    iz_tf w; ((iz_sock_fn)IZ_P(vt, 0x3b8))(&w, hand, wrist, 0); float n[4], b[4]; iz_inv((const float *)(hand + 0x190), n); iz_mul(n, w.q, b);
    const bool r = !(iz_sane(b, 4, 1.01f) && iz_abs(b[1]) > iz_abs(b[2]));      // con arma la muneca esta en (0,1,0,0); suelta, en (0,0,1,0)
    if (was != r) { was = r; if (lines++ < 40) iz_note(r ? "derecha: animacion del reves, se corrige;" : "derecha: animacion del derecho;", " muneca", b, 4, NULL, NULL, 0); }
    return r;
}
static void iz_right(char *c)
{
    static float rq[4] __attribute__((aligned(16))), rp[3]; static uint32_t n; static uint64_t fly, told; static bool no, seen;
    if (iz_who != c) { iz_rmine = iz_rack = no = seen = false; n = 0; fly = 0; }
    char *hand = IZ_P(c, 0x818), *mc = IZ_P(c, 0x940); if (!iz_c[10] || !hand || !mc) return;
    void **list = IZ_P(c, 0xb98); char *gun = list && *(uint8_t *)(c + 0xaf8) < *(int32_t *)(c + 0xba0) ? list[*(uint8_t *)(c + 0xaf8)] : NULL, *root = gun ? IZ_P(gun, 0x168) : NULL;
    void *mesh = gun ? ((iz_mesh_fn)IZ_P(IZ_P(gun, 0), 0x608))(gun) : NULL, *up = root ? IZ_P(root, 0xf0) : NULL; const bool none = *(uint8_t *)(c + IZ_NOGUN) == 1, held = up == (void *)mc, hung = none && mesh && up && !held && up != IZ_P(c, 0x3f8);
    iz_menu(gun);
    if (hung) iz_rack = true; else if (held) iz_rack = false;
    uint64_t t = hs.now_us(); iz_snap s; const bool quest = iz_get(&s) && s.t && hs_since(t, s.t) < 300000 && s.r;
    if (held && !seen && IZ_P(hand, 0xf0) == mesh) { seen = true; iz_note("derecha con el arma:", " arma_desde_el_mando_cm", (const float *)(root + 0x1e0), 3, " mano_desde_el_arma_cm", (const float *)(hand + 0x1e0), 3); }
    if (!iz_rmine) {
        if (!hung) no = false;
        n = hung && quest && !no ? n + 1 : 0; if (n < 10) return;
        n = 0; no = true; IZ_FN(iz_one_fn, IZ_RGRAB)(c);      // el juego la pone un momento en la pistola colgada: de ahi sale la postura exacta
        bool ok = IZ_P(hand, 0xf0) == mesh; float m[4], q[4], d[3];
        if (ok) {
            const float *gq = (const float *)(root + 0x190), *gp = (const float *)(root + 0x1a0), *hq = (const float *)(hand + 0x190), *hp = (const float *)(hand + 0x1a0); iz_inv(gq, m); iz_mul(m, hq, q); for (int i = 0; i < 3; i++) d[i] = hp[i] - gp[i];
            iz_turn(m, d, d); ok = iz_sane(gq, 4, 1.01f) && iz_sane(hq, 4, 1.01f) && iz_unit(q) && iz_sane(d, 3, 60.f);
        }
        if (ok) { IZ_FN(iz_attach_fn, IZ_ATTACH)(hand, mc, (const void *)(hs_code_base + IZ_KEEP), 0); ok = IZ_P(hand, 0xf0) == (void *)mc; }
        if (!ok) { iz_rbad++; IZ_FN(iz_one_fn, IZ_RDROP)(c); iz_note("derecha: no se pudo soltar, queda como la tenia el juego", NULL, NULL, 0, NULL, NULL, 0); return; }
        for (int i = 0; i < 4; i++) rq[i] = q[i];
        for (int i = 0; i < 3; i++) rp[i] = d[i];
        iz_rmine = true; iz_rtakes++; fly = 0; told = t; iz_note("derecha suelta, el arma cuelga:", " giro", rq, 4, " sitio_cm", rp, 3);
    } else {
        if (hung) fly = 0; else if (!fly) fly = t;
        if (held) { iz_rback(c, hand, mc, true); return; }
        if (!quest || (fly && hs_since(t, fly) > 3000000)) { if (!quest) no = false; iz_rback(c, hand, mc, !none); return; }      // fp-0.13: tras un corte de senal se vuelve a soltar (antes ya no volvia en esa capsula)
             // con el DualShock, o si la pistola no llega
        if (IZ_P(hand, 0xf0) != (void *)mc) { iz_rfix++; IZ_FN(iz_attach_fn, IZ_ATTACH)(hand, mc, (const void *)(hs_code_base + IZ_KEEP), 0); if (IZ_P(hand, 0xf0) != (void *)mc) { iz_rmine = false; iz_rbad++; return; } }
        if (hs_since(t, told) > 5000000) { told = t; iz_note("derecha sigue suelta:", " tenia_cm", (const float *)(hand + 0x1e0), 3, " mando_cm", (const float *)(mc + 0x1e0), 3); }
    }
    static const float half[4] = { 1, 0, 0, 0 }; float q[4] __attribute__((aligned(16))); if (iz_rturned(hand)) iz_mul(rq, half, q); else for (int i = 0; i < 4; i++) q[i] = rq[i];
    IZ_FN(iz_place_fn, IZ_PLACE)(hand, (iz_v3){ rp[0], rp[1], rp[2] }, IZ_FN(iz_torot_fn, IZ_TOROT)(q), 0, NULL, 1); iz_rfrees++;
}
static void iz_hand(char *c)
{
    static float bq[4], bp[3], gl[3]; static bool bok, gok, seen; static uint32_t far; static void *gm; static uint64_t sock, told;
    iz_ticks++; uint64_t t = hs.now_us(); if (iz_who != c) { iz_who = c; iz_led = bok = gok = iz_mine = seen = false; gm = NULL; }
    char *hand = IZ_P(c, 0x810), *mc = IZ_P(c, 0x940); if (!hand || !mc) return;
    void *root = IZ_P(mc, 0xf0), *par = IZ_P(hand, 0xf0); if (!root || root == (void *)hand) return;
    void **list = IZ_P(c, 0xb98), *gun = list && *(uint8_t *)(c + 0xaf8) < *(int32_t *)(c + 0xba0) ? list[*(uint8_t *)(c + 0xaf8)] : NULL;
    void *mesh = gun ? ((iz_mesh_fn)IZ_P(IZ_P(gun, 0), 0x608))(gun) : NULL;
    if (!sock) IZ_FN(iz_name_fn, IZ_NAME)(&sock, "SecondaryHandAttachment", 1);      // el nombre que usa la orden de agarrar del juego
    if (iz_mine && par != root) { if (iz_was != root) iz_out++; else iz_in++; }      // la recogio el juego: despues de nuestra ultima vez, o ahora en su funcion
    if (iz_mine || (par == mesh && mesh)) iz_arm(t, c, hand, mc, iz_mine);      // lo que se vio en la imagen anterior
    // El punto de agarre del arma, visto desde el mando que la lleva. Se promedia: el arma va un poco por detras del mando.
    if (mesh && !iz_rack) {      // colgada en la capsula no se puede agarrar
        if (par == mesh && *(uint64_t *)(hand + 0x158)) iz_sk = sock = *(uint64_t *)(hand + 0x158);      // el que uso el juego con esta arma
        else if (!iz_sk) iz_sk = sock;      // fp-0.12: si el juego empieza con la mano en el cuerpo, aun no lo ha usado; sin esto el brazo se quedaba en el arma hasta el primer agarre
        iz_tf w; ((iz_sock_fn)IZ_P(IZ_P(mesh, 0), 0x3b8))(&w, mesh, sock, 0); const float *mq = (const float *)(mc + 0x190), *mp = (const float *)(mc + 0x1a0); float n[4], d[3] = { w.p[0] - mp[0], w.p[1] - mp[1], w.p[2] - mp[2] };
        iz_inv(mq, n); iz_turn(n, d, d);
        if (!iz_sane(d, 3, 150.f) || !iz_sane(mq, 4, 1.01f)) { gok = false; iz_grip_set(NULL, false); }
        else {
            bool neu = !gok || gm != mesh; for (int i = 0; i < 3; i++) gl[i] = neu ? d[i] : gl[i] + (d[i] - gl[i]) * .1f;
            gm = mesh; gok = true; const float g[3] = { gl[1] * .01f, gl[2] * .01f, -gl[0] * .01f }; iz_grip_set(g, true); if (neu) { iz_note("arma nueva:", " agarre_cm", gl, 3, NULL, NULL, 0); seen = false; }
            if (!seen && par == mesh) {      // como la lleva el juego en esta arma: sirve para corregir la postura de la mano suelta
                float hq[4], e[3]; const float *wq = (const float *)(hand + 0x190), *wp = (const float *)(hand + 0x1a0); iz_mul(n, wq, hq); for (int i = 0; i < 3; i++) e[i] = wp[i] - mp[i];
                iz_turn(n, e, e); seen = true; iz_note("en el arma, vista desde el mando:", " giro", hq, 4, " sitio_cm", e, 3);
            }
        }
    } else if (gok) { gok = false; gm = NULL; iz_grip_set(NULL, false); }
    // De los ejes que se entregaron a los del juego: giro alrededor de la vertical y desplazamiento. Casi nunca cambia; se promedia para no arrastrar el retraso del arma.
    iz_snap s; bool live = iz_get(&s) && s.t && hs_since(t, s.t) < 300000;
    if (live) {
        float mq[4] __attribute__((aligned(16))), gq[4], q[4], v[3], m[3]; const iz_v3 r = *(const iz_v3 *)(mc + 0x1ec); const float *mp = (const float *)(mc + 0x1e0);
        IZ_FN(iz_toquat_fn, IZ_TOQUAT)(mq, &r); iz_ue_q(s.gq, gq); iz_inv(gq, gq); iz_mul(mq, gq, q); float tilt = iz_len(q); (void)tilt; const float raw[4] = { q[0], q[1], q[2], q[3] };
        q[0] = q[1] = 0; bool ok = iz_unit(q) && iz_sane(mp, 3, 1e6f); iz_ue_p(s.gp, v);
        if (ok) {
            iz_turn(q, v, v); for (int i = 0; i < 3; i++) m[i] = mp[i] - v[i];
            float dot = q[2] * bq[2] + q[3] * bq[3], e[3] = { m[0] - bp[0], m[1] - bp[1], m[2] - bp[2] }; bool off = !bok || iz_abs(dot) < .985f || iz_len(e) > 30.f;      // 20 grados o 30 cm
            far = off ? far + 1 : 0; float k = !bok || far >= 10 ? 1.f : off ? 0.f : .05f, g = dot < 0 ? -1.f : 1.f;
            for (int i = 0; i < 4; i++) bq[i] = bq[i] * (1.f - k) + q[i] * g * k;
            for (int i = 0; i < 3; i++) bp[i] += (m[i] - bp[i]) * k;
            if (k == 1.f) { far = 0; iz_note("ejes:", " giro_sin_corregir", raw, 4, " origen_cm", bp, 3); }
            bok = iz_unit(bq);
        }
    }
    bool want = live && bok && s.st == IZ_FREE; iz_led = live && bok && s.st != IZ_NONE;
    if (want) {
        float lq[4], lp[3], q[4] __attribute__((aligned(16))), o[3] = { (float)iz_c[3], (float)iz_c[4], (float)iz_c[5] }, f[4] __attribute__((aligned(16))); const iz_v3 fr = { (float)iz_c[6], (float)iz_c[7], (float)iz_c[8] };
        iz_ue_q(s.lq, lq); iz_ue_p(s.lp, lp); iz_mul(bq, lq, q); if (!iz_unit(q)) return;
        iz_turn(bq, lp, lp); iz_turn(q, o, o); for (int i = 0; i < 3; i++) lp[i] += bp[i] + o[i];
        IZ_FN(iz_toquat_fn, IZ_TOQUAT)(f, &fr); iz_mul(q, f, q); if (!iz_unit(q) || !iz_sane(lp, 3, 1e6f)) return;
        if (par != root) { IZ_FN(iz_attach_fn, IZ_ATTACH)(hand, root, (const void *)(hs_code_base + IZ_KEEP), 0); if (IZ_P(hand, 0xf0) != root) { iz_mine = false; return; } }
        if (!iz_mine) { iz_mine = true; iz_takes++; told = 0; iz_note(par == mesh ? "suelta, estaba en el arma:" : par == IZ_P(c, 0x3f8) ? "suelta, estaba en el cuerpo:" : "suelta, estaba en otro sitio:", " sitio_cm", lp, 3, " mando_derecho_cm", (const float *)(mc + 0x1e0), 3); }
        else if (hs_since(t, told) > 5000000) { told = t; const float *wp = (const float *)(hand + 0x1e0); iz_note(par == root ? "sigue suelta:" : par == mesh ? "sigue suelta, el juego la llevo al arma:" : "sigue suelta, el juego la llevo a otro sitio:", " pedido_cm", lp, 3, " tenia_cm", wp, 3); }
        IZ_FN(iz_place_fn, IZ_PLACE)(hand, (iz_v3){ lp[0], lp[1], lp[2] }, IZ_FN(iz_torot_fn, IZ_TOROT)(q), 0, NULL, 1); iz_frees++;
    } else if (iz_mine) {
        IZ_FN(iz_one_fn, IZ_GRAB)(c); if (IZ_P(hand, 0xf0) == root) IZ_FN(iz_one_fn, IZ_DROP)(c);      // sin arma no hay donde agarrar: donde la dejaria el juego
        iz_mine = false; iz_backs++; seen = false; iz_note(IZ_P(hand, 0xf0) == mesh ? "agarra el arma" : "devuelta al cuerpo", NULL, NULL, 0, NULL, NULL, 0);
    }
}
static SYSV void iz_tick(void *c, float dt)
{
    char *h = IZ_P(c, 0x810); iz_was = h ? IZ_P(h, 0xf0) : NULL; ((iz_tick_fn)(void *)iz_real)(c, dt);
    uint64_t t = hs.now_us(); iz_right((char *)c); iz_hand((char *)c); uint32_t us = (uint32_t)hs_since(hs.now_us(), t); iz_us += us; if (us > iz_usmax) iz_usmax = us;
}
// La animacion del cuerpo. Sus variables van seguidas y se reconocen por sus valores de fabrica; si no estan tal cual, no se toca nada. Distancias desde la primera (HeadToActorTransform).
enum { AN_C2A = 0x60, AN_A2M = 0x1b0, AN_CH2M = 0x210, AN_POLE = 0x2d0, AN_CLAV = 0x318, AN_SPEED = 0x32c, AN_CAN = 0x331, AN_ON = 0x332, AN_BLEND = 0x334, AN_SHO = 0x370, AN_LEN = 0x3a0, AN_BACK = 0x3a4, AN_HEAD = 0x3b0, AN_DOT = 0x3d4, AN_BACKDOT = 0x3d8, AN_CROUCH = 0x3dc, AN_HELMET = 0x498, AN_NOHAND = 0x4bd, AN_END = 0x4c8 };
static char *iz_anim;
#define AN_F(a, o) (*(float *)((a) + (o)))
static bool iz_like(const char *p, const float *v, int n) { for (int i = 0; i < n; i++) if (!(iz_abs(((const float *)p)[i] - v[i]) < .001f)) return false; return true; }
static bool iz_pole_ok(const float *p) { return iz_abs(p[0] - 10) < .001f && iz_abs(p[1] * p[1] + p[2] * p[2] - 2600) < 2.f; }      // el de fabrica (10, -10, -50) o ese mismo girado por nosotros
static bool iz_anim_ok(const char *a)
{
    static const float len[1] = { 52 }, head[6] = { 162, 125, 96, 0, 0, 104.9285f }, cr[6] = { 0, 0, 48.6604f, 0, 0, 28.479f }, hm[3] = { 6, 0, -6 }, sp[1] = { 4 };
    return iz_like(a + AN_LEN, len, 1) && iz_like(a + AN_HEAD, head, 6) && iz_like(a + AN_CROUCH, cr, 6) && iz_like(a + AN_HELMET, hm, 3) && iz_pole_ok((const float *)(a + AN_POLE)) && iz_like(a + AN_SPEED, sp, 1);
}
static void iz_anim_find(char *o)      // o: quien hace la pregunta. Se busca una vez por animacion nueva
{
    static char *last; static uint32_t tries, at; static const float back[1] = { 48 }, dot[2] = { .1f, .2f };
    if (iz_anim && o == last && iz_anim_ok(iz_anim)) return;
    if (iz_anim) last = NULL;
    iz_anim = NULL; if (!o || o == last || ((uint64_t)o & 15) || tries >= 40) return;
    last = o; tries++; uint64_t can = 0;
    for (int pass = at ? 0 : 1; pass < 2; pass++) for (uint32_t k = pass ? 0x300 : at; k < 0x9000; k += 16) {
        char *a = o + k; uint64_t end = (uint64_t)a + AN_END; if (can < end) { uint64_t p = (uint64_t)a & ~4095ull; if (!vr_can_rd(p, 8192)) break; can = p + 8192; }
        if (AN_F(a, AN_LEN) == 52.f && iz_anim_ok(a) && iz_like(a + AN_BACK, back, 1) && iz_like(a + AN_DOT, dot, 2) && hs_can_write((uint64_t)a + AN_BACK, AN_BACKDOT + 4 - AN_BACK) && hs_can_write((uint64_t)a + AN_POLE, 12)) { at = k; iz_anim = a; iz_nanim++; const float f[1] = { (float)k }; iz_note("animacion del brazo encontrada:", " en", f, 1, NULL, NULL, 0); return; }
        if (!pass) { can = 0; break; }
    }
    iz_note("esta animacion no es la esperada: el brazo queda como en la 0.8", NULL, NULL, 0, NULL, NULL, 0);
}
static void iz_to(const float *tf, const float *v, float *o) { float k = tf[8], a[3] = { v[0] * k, v[1] * k, v[2] * k }; iz_turn(tf, a, a); for (int i = 0; i < 3; i++) o[i] = a[i] + tf[4 + i]; }
static bool iz_from(const float *tf, const float *v, float *o) { float n[4], a[3]; if (!(tf[8] > .05f && tf[8] < 20.f)) return false; iz_inv(tf, n); for (int i = 0; i < 3; i++) a[i] = v[i] - tf[4 + i]; iz_turn(n, a, a); for (int i = 0; i < 3; i++) o[i] = a[i] / tf[8]; return true; }
#define IZ_REACH 51.f
static float iz_atan2(float y, float x)      // grados; error menor de 0,01
{
    float ax = iz_abs(x), ay = iz_abs(y), hi = ax > ay ? ax : ay, lo = ax > ay ? ay : ax; if (!(hi > 1e-6f)) return 0;
    float z = lo / hi, s = z * z, r = ((((((-.0040540580f * s + .0218612288f) * s - .0559098861f) * s + .0964200441f) * s - .1390853351f) * s + .1994653599f) * s - .3332985605f) * s * z + .9999993329f * z;
    r *= 57.29577951f; if (ay > ax) r = 90 - r; if (x < 0) r = 180 - r; return y < 0 ? -r : r;
}
static float iz_curve(float x)      // PoleVectorRotationCurve del juego: grados de giro de la muneca -> grados de codo
{
    static const float k[4][3] = { { -144.476135f, 9.0846405f, -.01524f }, { .0462189f, 19.8550262f, .1187066f }, { 89.9914246f, 47.1575317f, .4368303f }, { 175.1670837f, 150, 0 } };
    if (!(x > -144.576141f) || x >= k[3][0]) return 150;
    if (x < k[0][0]) return 150 + (x + 144.576141f) / .100006f * (k[0][1] - 150);
    int i = x < k[1][0] ? 0 : x < k[2][0] ? 1 : 2; const float *a = k[i], *b = k[i + 1]; float d = b[0] - a[0], t = (x - a[0]) / d, u = 1 - t;
    return u * u * u * a[1] + 3 * u * u * t * (a[1] + a[2] * d / 3) + 3 * u * t * t * (b[1] - b[2] * d / 3) + t * t * t * b[1];
}
static float iz_bend(const float *ch, const float *q)      // la cuenta del juego para el codo izquierdo. ch: el pecho; q: un mando; los dos vistos desde el cuerpo
{
    static const float X[3] = { 1, 0, 0 }, Y[3] = { 0, 1, 0 }, Z[3] = { 0, 0, 1 }; float n[4], r[4], f[3], y[3], z[3]; iz_inv(ch, n); iz_mul(n, q, r); if (!iz_unit(r)) return 19.85f;
    iz_turn(r, X, f); iz_turn(r, Y, y); iz_turn(r, Z, z); float l = iz_sqrt(f[0] * f[0] + f[1] * f[1]), roll = l > 1e-4f ? iz_atan2((z[1] * f[0] - z[0] * f[1]) / l, (y[1] * f[0] - y[0] * f[1]) / l) : 0;
    float k = f[2] * f[2], c = iz_curve(roll); if (k > 1) k = 1; return c + (5 - 5 * f[2] - c) * k;
}
static volatile uint32_t iz_elb; static float iz_elmax;
// El juego gira el punto hacia el que dobla el codo (AN_POLE) con lo que salga del mando derecho. Se le da ese punto ya girado al reves y con lo que toca al izquierdo. o: la muneca izquierda vista desde el derecho.
static void iz_elbow(char *a, const float *o, bool ours)
{
    static float now; static bool on; static uint64_t was; float *p = &AN_F(a, AN_POLE); uint64_t t = hs.now_us();
    if (!ours && !on) { if (p[1] != -10.f || p[2] != -50.f) { p[1] = -10; p[2] = -50; } return; }
    const float *ch = (const float *)(a + AN_CH2M), *c2a = (const float *)(a + AN_C2A), *a2m = (const float *)(a + AN_A2M); float g[4], q[4], n[4], f[4] __attribute__((aligned(16)));
    iz_mul(a2m, c2a, g); float right = iz_bend(ch, g), want = right;
    if (ours) { const iz_v3 fr = { (float)iz_c[6], (float)iz_c[7], (float)iz_c[8] }; IZ_FN(iz_toquat_fn, IZ_TOQUAT)(f, &fr); iz_inv(f, n); iz_mul(g, o, q); iz_mul(q, n, q); want = iz_bend(ch, q); }
    if (!on) { now = right; was = t; on = true; }
    float k = (float)hs_since(t, was) / 60000.f; was = t; if (k > .3f) k = .3f; now += (want - now) * k;      // sin saltos al soltar, al agarrar ni al dar la vuelta a la muneca
    if (!(now >= -1 && now <= 181)) now = right;
    float d = right - now; if (!ours && iz_abs(d) < .2f) { on = false; p[1] = -10; p[2] = -50; return; }
    static const float N[3] = { 10, -10, -50 }; const iz_v3 e = { 0, 0, -d }; float v[3]; IZ_FN(iz_toquat_fn, IZ_TOQUAT)(f, &e); iz_turn(f, N, v); if (!iz_pole_ok(v)) return;
    p[1] = v[1]; p[2] = v[2]; iz_elb++; if (iz_abs(d) > iz_elmax) iz_elmax = iz_abs(d);
}
static void iz_reach(void *c, char *st, float *o, bool hand)      // o: la muneca que se contesta, vista desde los mandos
{
    if (c != iz_who || !iz_c[9]) return;
    iz_anim_find(IZ_P(st, 0x18)); char *a = iz_anim; if (!a) return;
    bool use = iz_led && *(uint8_t *)(a + AN_CAN) == 1; const float side = use ? -2.f : .1f, sback = use ? -2.f : .2f, lback = use ? 1000.f : 48.f;
    if (AN_F(a, AN_DOT) != side) { AN_F(a, AN_DOT) = side; iz_noside++; }
    if (AN_F(a, AN_BACKDOT) != sback) AN_F(a, AN_BACKDOT) = sback;
    if (AN_F(a, AN_BACK) != lback) AN_F(a, AN_BACK) = lback;
    iz_elbow(a, o, use && hand);
    if (!use) return;
    if (!*(uint8_t *)(a + AN_ON)) iz_hid++;
    // hombro -> pecho (girado por la clavicula) -> cuerpo; muneca -> mandos -> personaje -> cuerpo. Las mismas cuentas que hace el juego justo despues
    const float *sh = (const float *)(a + AN_SHO), *ch = (const float *)(a + AN_CH2M), *c2a = (const float *)(a + AN_C2A), *a2m = (const float *)(a + AN_A2M); float r[4] __attribute__((aligned(16))), s[3], w[3], d[3]; const iz_v3 cl = { 0, AN_F(a, AN_CLAV), 0 };
    IZ_FN(iz_toquat_fn, IZ_TOQUAT)(r, &cl); iz_turn(r, sh + 4, s); iz_to(ch, s, s); iz_to(c2a, o + 4, w); iz_to(a2m, w, w); for (int i = 0; i < 3; i++) d[i] = w[i] - s[i];
    float k = sh[8] * ch[8], l = iz_len(d) / k; if (!(k > .05f && k < 20.f) || !(l >= 0 && l < 1000.f)) return;
    if (l > iz_long) iz_long = l;
    if (l <= IZ_REACH) return;
    for (int i = 0; i < 3; i++) w[i] = s[i] + d[i] * (IZ_REACH / l);
    if (!iz_from(a2m, w, w) || !iz_from(c2a, w, w) || !iz_sane(w, 3, 1e5f)) return;
    for (int i = 0; i < 3; i++) o[4 + i] = w[i];
    iz_short++;
}
// Las dos ordenes con nombre. Pila del juego: en +0x20, por donde va; al volver sin ejecutar hay que pasar la marca de fin, como hace la suya.
typedef void (SYSV *iz_ord_fn)(void *, char *, void *);
static void iz_order(int k, void *c, char *st, void *r)
{
    if (iz_mine && c == iz_who) { uint64_t *p = (uint64_t *)(st + 0x20); if (*p) ++*p; iz_ign++; return; }
    // Agarrando: si el brazo se suelta una imagen suelta, el juego manda soltar tambien la mano. Solo se le hace caso si lo quita de verdad (cinematica, sin armas, caido)
    if (k == 1 && iz_led && c == iz_who && iz_anim && iz_anim_ok(iz_anim) && AN_F(iz_anim, AN_BLEND) > .8f && !*(uint8_t *)(iz_anim + AN_NOHAND)) { uint64_t *p = (uint64_t *)(st + 0x20); if (*p) ++*p; iz_held++; return; }
    ((iz_ord_fn)(void *)(hs_code_base + iz_ord[k][1]))(c, st, r);
}
static __attribute__((aligned(16))) SYSV void iz_ord2(void *c, char *st, void *r)      // "esta suelta?"
{
    ((iz_ord_fn)(void *)(hs_code_base + iz_ord[2][1]))(c, st, r); iz_asks++; if (iz_mine && c == iz_who && iz_c[9] && r && *(uint8_t *)r) { *(uint8_t *)r = 0; iz_noes++; }
}
static void *iz_gun(char *c)
{
    void **l = IZ_P(c, 0xb98), *g = l && *(uint8_t *)(c + 0xaf8) < *(int32_t *)(c + 0xba0) ? l[*(uint8_t *)(c + 0xaf8)] : NULL; return g ? ((iz_mesh_fn)IZ_P(IZ_P(g, 0), 0x608))(g) : NULL;
}
// "donde va la muneca?": el juego contesta el agarre del arma, medido desde el arma. Con el mismo agarre medido desde el mundo se sabe donde esta el origen, y se le contesta la mano medida desde ahi.
static void iz_ord3b(void *c, void *r)
{
    if (!iz_mine || c != iz_who || !iz_c[9] || !iz_sk || !r) return;
    char *hand = IZ_P(c, 0x810); void *mesh = iz_gun(c); if (!hand || !mesh) return;
    iz_tf w, a; iz_sock_fn f = (iz_sock_fn)IZ_P(IZ_P(mesh, 0), 0x3b8); f(&w, mesh, iz_sk, 0); f(&a, mesh, iz_sk, 1); float *o = (float *)r, k = w.s[0] / a.s[0];
    for (int i = 0; i < 3; i++) if (!(iz_abs(o[4 + i] - a.p[i]) < .01f)) return;      // contesto otra cosa: se deja
    const float *hq = (const float *)(hand + 0x190), *hp = (const float *)(hand + 0x1a0); float n[4], t[4], q[4], d[3]; if (!(k > .05f && k < 20.f)) return;
    iz_inv(w.q, n); iz_mul(a.q, n, t); iz_mul(t, hq, q); for (int i = 0; i < 3; i++) d[i] = (hp[i] - w.p[i]) / k; iz_turn(t, d, d); for (int i = 0; i < 3; i++) d[i] += a.p[i];
    if (!iz_unit(q) || !iz_sane(d, 3, 1e5f)) return;
    for (int i = 0; i < 4; i++) o[i] = q[i];
    for (int i = 0; i < 3; i++) o[4 + i] = d[i];
    iz_moved++;
}
static __attribute__((aligned(16))) SYSV void iz_ord3(void *c, char *st, void *r) { ((iz_ord_fn)(void *)(hs_code_base + iz_ord[3][1]))(c, st, r); iz_wrist++; uint32_t n = iz_moved; iz_ord3b(c, r); if (r) iz_reach(c, st, (float *)r, iz_moved != n); }
// "a que distancia del hombro esta el arma?" y "cual es el limite?"
static __attribute__((aligned(16))) SYSV void iz_ord6(void *c, char *st, void *r) { ((iz_ord_fn)(void *)(hs_code_base + iz_ord[6][1]))(c, st, r); if (r && c == iz_who) iz_lim = *(float *)r; }
static __attribute__((aligned(16))) SYSV void iz_ord5(void *c, char *st, void *r)
{
    ((iz_ord_fn)(void *)(hs_code_base + iz_ord[5][1]))(c, st, r); if (!r || c != iz_who) return;
    uint64_t f[32] = { 0 }; float top = 0; ((iz_ord_fn)(void *)(hs_code_base + iz_ord[6][1]))(c, (char *)f, &top);      // el limite de ahora mismo; con la pila a cero no hay nada que avanzar
    float v = *(float *)r; iz_dist = v; iz_lim = top; if (!(top > 1.f && top < 1000.f) || !(v > top * .9f)) return;
    iz_far++; if (iz_led && iz_c[9]) { *(float *)r = top * .9f; iz_kept++; }
}
// "hacia donde gira la muneca?": el juego mira si la mano esta en el arma para elegir la cuenta. Durante esta sola llamada se le dice que si; al volver queda como estaba.
static __attribute__((aligned(16))) SYSV void iz_ord4(void *c, char *st, void *r)
{
    char *hand = iz_mine && c == iz_who && iz_c[9] && iz_sk ? IZ_P(c, 0x810) : NULL; void *mesh = hand ? iz_gun(c) : NULL, *par = NULL; uint64_t name = 0;
    if (mesh) { par = IZ_P(hand, 0xf0); name = *(uint64_t *)(hand + 0x158); IZ_P(hand, 0xf0) = mesh; *(uint64_t *)(hand + 0x158) = iz_sk; iz_bent++; }
    ((iz_ord_fn)(void *)(hs_code_base + iz_ord[4][1]))(c, st, r);
    if (mesh) { IZ_P(hand, 0xf0) = par; *(uint64_t *)(hand + 0x158) = name; }
}
static __attribute__((aligned(16))) SYSV void iz_ord0(void *c, char *st, void *r) { iz_order(0, c, st, r); }
static __attribute__((aligned(16))) SYSV void iz_ord1(void *c, char *st, void *r) { iz_order(1, c, st, r); }
static void iz_rorder(int k, void *c, char *st, void *r) { if (iz_rmine && c == iz_who) { uint64_t *p = (uint64_t *)(st + 0x20); if (*p) ++*p; iz_rign++; return; } ((iz_ord_fn)(void *)(hs_code_base + iz_ord[k][1]))(c, st, r); }      // agarrar y soltar, de la derecha
static __attribute__((aligned(16))) SYSV void iz_ord7(void *c, char *st, void *r) { iz_rorder(7, c, st, r); }
static __attribute__((aligned(16))) SYSV void iz_ord8(void *c, char *st, void *r) { iz_rorder(8, c, st, r); }

// --- encontrar al personaje ---
static bool iz_rd(uint64_t p, uint64_t *v) { if ((p & 7) || !vr_can_rd(p, 8)) return false; *v = *(const volatile uint64_t *)p; return *v != 0; }
static bool iz_check(void)      // una sola vez: las huellas
{
    static int r; if (r) return r > 0;
    r = -1; for (int i = 0; i < IZ_NF; i++) {
        uint64_t p = hs_code_base + iz_f[i].at; uint32_t h = 2166136261u; bool ok = hs_code_base && vr_can_rd(p, 64); if (ok) for (int k = 0; k < 64; k++) h = (h ^ ((const volatile uint8_t *)p)[k]) * 16777619u;
        if (!ok || h != iz_f[i].sum) { hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "MANO IZQ no se usa: "); tx_s(&x, ok ? "huella distinta en " : "no se puede leer "); tx_x(&x, iz_f[i].at); tx_c(&x, '\n'); hs.emit_now(x.b, x.n); return false; }
    }
    uint64_t v = hs_code_base + IZ_VT; if (!vr_can_rd(v, sizeof iz_vt) || ((const uint64_t *)v)[IZ_VT_T] != hs_code_base + iz_f[IZ_TICK].at) { iz_note("no se usa: la lista de funciones no coincide", NULL, NULL, 0, NULL, NULL, 0); return false; }
    for (int i = 0; i < IZ_VT_N; i++) iz_vt[i] = ((const uint64_t *)v)[i];
    iz_real = hs_code_base + iz_f[IZ_TICK].at; iz_vt[IZ_VT_T] = (uint64_t)(void *)iz_tick;
    r = 1; return true;
}
static void iz_orders(void);
static void iz_find(uint64_t t)      // dos veces por segundo, desde la pregunta por el arma
{
    static uint64_t at; if (!iz_c[0] || !__atomic_load_n(&iz_armed, __ATOMIC_ACQUIRE)) return;
    uint64_t w = __atomic_load_n(&at, __ATOMIC_RELAXED); if ((w && hs_since(t, w) < 500000) || !__atomic_compare_exchange_n(&at, &w, t, false, __ATOMIC_ACQ_REL, __ATOMIC_RELAXED) || !iz_check()) return;
    uint64_t e, g, l, u, pc, c, v, k, ours = (uint64_t)&iz_vt[2]; bool on = false;
    // motor -> partida -> primer jugador -> su control -> su personaje, y que el personaje reconozca ese control
    if (iz_rd(hs_code_base + IZ_ENGINE, &e) && iz_rd(e + 0xc70, &g) && iz_rd(g + 0x38, &l) && iz_rd(l, &u) && iz_rd(u + 0x30, &pc) && iz_rd(pc + 0x3b0, &c) && iz_rd(c, &v) && iz_rd(c + 0x3d0, &k) && k == pc) {
        if (v == ours) on = true;
        else if (v == hs_code_base + IZ_VT + 16 && hs_can_write(c, 8)) { on = __atomic_compare_exchange_n((uint64_t *)c, &v, ours, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST); if (on) iz_orders(); if (on && iz_retry++ < 20) iz_note("personaje encontrado", NULL, NULL, 0, NULL, NULL, 0); }
    }
    __atomic_store_n(&iz_on, on, __ATOMIC_RELEASE);
}
static void iz_orders(void)      // si alguna no es como se espera, se deja: la mano se coloca igual en cada imagen
{
    static void *const f[IZ_ORD_N] = { (void *)iz_ord0, (void *)iz_ord1, (void *)iz_ord2, (void *)iz_ord3, (void *)iz_ord4, (void *)iz_ord5, (void *)iz_ord6, (void *)iz_ord7, (void *)iz_ord8 }; static const char *const no[IZ_ORD_N] = { "orden de agarrar", "orden de soltar", "pregunta por la mano", "sitio de la muneca", "giro de la muneca", "distancia al hombro", "limite del hombro", "orden de agarrar, derecha", "orden de soltar, derecha" };
    static bool done; if (done) return;
    done = true; for (int k = 0; k < IZ_ORD_N; k++) {
        uint64_t o, v, real = hs_code_base + iz_ord[k][1]; bool ok = iz_rd(hs_code_base + iz_ord[k][0], &o) && iz_rd(o + IZ_ORD_F, &v) && v == real && hs_can_write(o + IZ_ORD_F, 16) && !*(const volatile uint64_t *)(o + IZ_ORD_F + 8);
        if (ok) ok = !((uint64_t)f[k] & 1) && __atomic_compare_exchange_n((uint64_t *)(o + IZ_ORD_F), &v, (uint64_t)f[k], false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
        iz_nord += ok; if (!ok) iz_note("no es como se esperaba, no se toca: ", no[k], NULL, 0, NULL, NULL, 0);
    }
}
// --- seguro propio: si la vez anterior se corto con esto en marcha, esta vez no se usa. Lo lleva el hilo de observacion. ---
static struct { int (*load)(void); bool (*save)(char c); } iz_m;
static void iz_service(char main_mark)      // main_mark: la marca general; C = en VR, M = menu de la PS4 abierto, B = todo bien
{
    static char now; static bool blocked, read; iz_drain(); if (!iz_c[0] || !iz_m.load) return;
    if (!read) { read = true; int c = iz_m.load(); blocked = c == 'C' || c == 'F' || c < 0; if (blocked) { iz_m.save('F'); mw_line(mw.now_us()); mw_s("MANO IZQ apagada: la vez anterior el juego se corto con ella en marcha\n"); mw_flush(); } else now = (char)c; }
    if (blocked) return;
    char w = main_mark == 'C' ? 'C' : 'B'; if (w != now) { if (!iz_m.save(w)) { blocked = true; __atomic_store_n(&iz_armed, 0, __ATOMIC_RELEASE); return; } now = w; }
    if (now == 'C') __atomic_store_n(&iz_armed, 1, __ATOMIC_RELEASE);
}
static __attribute__((unused)) void iz_summary(void)
{
    iz_drain();
    static const struct { const char *n; volatile uint32_t *v; } k[] = { { "MANO IZQ: puesta=", &iz_on }, { " permitida=", &iz_armed }, { " imagenes=", &iz_ticks }, { " suelta=", &iz_frees }, { " soltadas=", &iz_takes }, { " devueltas=", &iz_backs }, { " agarres=", &iz_grabs }, { " fin_agarre=", &iz_drops }, { " sujetas_con_gatillo=", &iz_locks }, { " animaciones=", &iz_nanim }, { " muneca_acercada=", &iz_short }, { " lado_anulado=", &iz_noside }, { " mano_no_soltada=", &iz_held }, { " brazo_escondido=", &iz_hid }, { " codo_propio=", &iz_elb }, { " personajes=", &iz_retry }, { " ordenes_puestas=", &iz_nord }, { " ordenes_sin_efecto=", &iz_ign }, { " recogida_en_su_funcion=", &iz_in }, { " recogida_despues=", &iz_out }, { " preguntas_mano=", &iz_asks }, { " contestadas_que_no=", &iz_noes }, { " preguntas_muneca=", &iz_wrist }, { " munecas_llevadas=", &iz_moved }, { " munecas_giradas=", &iz_bent }, { " arma_lejos_del_hombro=", &iz_far }, { " brazo_mantenido=", &iz_kept }, { " derecha_suelta=", &iz_rtakes }, { " derecha_imagenes=", &iz_rfrees }, { " derecha_devuelta=", &iz_rbacks }, { " derecha_ordenes_sin_efecto=", &iz_rign }, { " derecha_resujetada=", &iz_rfix }, { " derecha_fallos=", &iz_rbad }, { " lineas_perdidas=", &iz_lost }, { " us_total=", &iz_us }, { " us_max=", &iz_usmax } };
    mw_s("    "); for (unsigned i = 0; i < sizeof k / sizeof *k; i++) { mw_s(k[i].n); mw_u(*k[i].v); } mw_s(" minimo_cm="); mw_u((uint64_t)(iz_near * 100)); mw_s(" muneca_mas_lejos_cm="); mw_u((uint64_t)iz_long); mw_s(" codo_corregido_grados="); mw_u((uint64_t)iz_elmax); mw_c('\n');
}
