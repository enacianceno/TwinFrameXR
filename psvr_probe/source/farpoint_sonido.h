// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// farpoint_sonido.h: el sonido 3D de Farpoint hacia la Quest (fp-0.2). Lo incluye hookslots.h detras de sonido.h.
// - El fondo (8 canales decimales, 1024 muestras a 48 kHz) sale por sceAudio3dAudioOutOutputs, con la misma lista { puerto, datos } que sceAudioOutOutputs: se copia igual.
// - Los sonidos sueltos llegan con sceAudio3dObjectSetAttributes: un canal cada uno, con volumen y posicion. Se suman al siguiente bloque del fondo, a un lado u otro segun su x.
// - La consola recibe siempre lo mismo que sin plugin; solo se cambia el fondo por silencio si la Quest pide callar la TV.
// Interfaz: shadPS4 audio3d.h (atributos: 1 datos, 3 posicion, 5 volumen, 7 borron y cuenta nueva). Sin volumen puesto, un objeto no suena (shadPS4 audio3d.cpp).
#pragma once
#define FO_OBJ 16
#define FO_SMP 2048u
typedef struct { bool used; uint32_t id, n, blocks; float gain, x, y, z, top, s[FO_SMP]; } fo_obj;      // n: muestras sin sumar aun
static fo_obj fo_o[FO_OBJ]; static int32_t fo_port; static volatile uint32_t fo_ol; static uint32_t fo_mixed, fo_full, fo_badpcm;
static void fo_olock(void) { for (int i = 0; i < 1000 && __atomic_exchange_n(&fo_ol, 1, __ATOMIC_ACQUIRE); i++) hs.sleep_us(50); }
static void fo_ofree(void) { __atomic_store_n(&fo_ol, 0, __ATOMIC_RELEASE); }
static fo_obj *fo_get(uint32_t id, bool add)
{
    fo_obj *e = NULL; for (int i = 0; i < FO_OBJ; i++) { if (fo_o[i].used && fo_o[i].id == id) return &fo_o[i]; if (!fo_o[i].used && !e) e = &fo_o[i]; }
    if (!add) return NULL;
    if (!e) { fo_full++; return NULL; }
    e->used = true; e->id = id; e->n = e->blocks = 0; e->gain = e->x = e->y = e->z = e->top = 0; return e;
}
static float fo_num(float v, float m) { return v > -m && v < m ? v : 0.f; }      // tampoco pasa lo que no es un numero
static void fo_set(uint32_t id, uint64_t p, uint32_t n)
{
    typedef struct { uint32_t id, pad; uint64_t v, size; } attr; typedef struct { uint32_t fmt, pad; uint64_t d; uint32_t n, pad2; } pcm;
    if (!sn_want() || !n || n > 16 || (p & 7) || !vr_can(p, n * sizeof(attr), VR_RD, NULL)) return;
    fo_olock(); fo_obj *o = fo_get(id, true); const attr *a = (const attr *)p;
    for (uint32_t i = 0; o && i < n; i++) {
        if (a[i].id == 7) { o->n = 0; o->gain = o->x = o->y = o->z = 0; continue; }
        if ((a[i].v & 3) || !a[i].v || a[i].size > 64 || !vr_can(a[i].v, (uint32_t)a[i].size, VR_RD, NULL)) continue;
        const float *f = (const float *)a[i].v;
        if (a[i].id == 5 && a[i].size >= 4) o->gain = fo_num(f[0], 16.f);
        if (a[i].id == 3 && a[i].size >= 12) { o->x = fo_num(f[0], 1e6f); o->y = fo_num(f[1], 1e6f); o->z = fo_num(f[2], 1e6f); }
        if (a[i].id == 1 && a[i].size >= 20 && !(a[i].v & 7)) {
            const pcm *q = (const pcm *)a[i].v; uint32_t w = q->fmt == 1 ? 4 : 2;
            if (q->fmt > 1 || !q->n || q->n > FO_SMP || (q->d & (w - 1)) || !vr_can(q->d, (uint64_t)q->n * w, VR_RD, NULL)) { fo_badpcm++; continue; }
            for (uint32_t k = 0; k < q->n; k++) o->s[k] = w == 4 ? fo_num(((const float *)q->d)[k], 8.f) : (float)((const int16_t *)q->d)[k] / 32768.f;
            o->n = q->n; o->blocks++;
        }
    }
    fo_ofree();
}
static void fo_objs(int32_t h, uint32_t n)      // desde sn_tap, con el fondo ya en sn_mix
{
    if (h != fo_port) return;
    static uint64_t said; static uint32_t lines; uint64_t t = hs.now_us(); bool say = hs_since(t, said) > 30000000 && lines++ < 240; if (say) said = t;
    fo_olock();
    for (int i = 0; i < FO_OBJ; i++) {
        fo_obj *o = &fo_o[i]; if (!o->used) continue;
        if (o->n && o->gain != 0.f) {
            float d = o->x * o->x + o->y * o->y + o->z * o->z, s = d > 1e-8f ? o->x * cad_rsqrt(d) : 0.f, l = .7071f * o->gain * (1.f - .7f * s), r = .7071f * o->gain * (1.f + .7f * s); uint32_t m = o->n < n ? o->n : n;
            for (uint32_t k = 0; k < m; k++) { float v = o->s[k]; sn_mix[k][0] += v * l; sn_mix[k][1] += v * r; v *= o->gain; if (v < 0) v = -v; if (v > o->top) o->top = v; }
            fo_mixed++;
        }
        o->n = 0;
        if (say) {      // para ajustarlo despues: que hay suelto, donde y como de fuerte. No se guarda sonido
            hs_txt x; x.n = 0; tx_t(&x, t); tx_s(&x, "SONIDO 3D objeto="); tx_u(&x, o->id); tx_s(&x, " bloques="); tx_u(&x, o->blocks); tx_s(&x, " volumen_x1000="); tx_u(&x, (uint32_t)((o->gain < 0 ? -o->gain : o->gain) * 1000.f)); tx_s(&x, " mas_fuerte_x1000="); tx_u(&x, (uint32_t)(o->top * 1000.f)); tx_s(&x, " posicion_cm="); const float p[3] = { o->x, o->y, o->z };
            for (int k = 0; k < 3; k++) { float v = p[k] * 100.f; if (k) tx_c(&x, ','); if (v < 0) { tx_c(&x, '-'); v = -v; } tx_u(&x, (uint64_t)v); } tx_c(&x, '\n'); hs.emit_now(x.b, x.n); o->top = 0;
        }
    }
    fo_ofree();
}
// El puerto del fondo, abierto por la libreria 3D: se apunta como uno normal, con su formato conocido.
static void fo_port_open(int32_t h, uint32_t len, uint32_t rate, uint32_t fmt)
{
    if (!sn_eligible(h)) return;
    sn_lock(); sn_port *p = sn_find(h, true), c; if (p) { p->len = len; p->fmt = fmt & 255; p->chan = sn_chans(p->fmt); p->known = p->fmt < 8 && len && len <= 2048 && !(len & 255) && rate == 48000; c = *p; fo_port = h; }
    __atomic_store_n(&sn_lk, 0, __ATOMIC_RELEASE); sn_open_n++; if (p) sn_say(&c, "3D abierto");
}
// El septimo argumento va por la pila: esta funcion lo recibe y lo vuelve a poner.
typedef uint64_t (*fo_fn7)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
static __attribute__((noinline)) uint64_t fo_hook_open7(HS_ARGS, uint64_t a7)
{
    __atomic_add_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL); hs_func *f = &hs_f[FO_FIRST + FO_AOPEN]; uint32_t n = __atomic_add_fetch(&f->calls, 1, __ATOMIC_RELAXED);
    uint64_t r = ((fo_fn7)(void *)f->real)(a1, a2, a3, a4, a5, a6, a7); const uint64_t a[6] = { a1, a2, a3, a4, a5, a6 };
    fo_note(FO_AOPEN, n, a, r, a7); fo_port_open((int32_t)r, (uint32_t)a5, (uint32_t)a6, (uint32_t)a7); __atomic_sub_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL); return r;
}
#define FO_IN(k) __atomic_add_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL); uint32_t n = __atomic_add_fetch(&hs_f[FO_FIRST + (k)].calls, 1, __ATOMIC_RELAXED); const uint64_t a[6] = { a1, a2, a3, a4, a5, a6 }
#define FO_OUT(k) fo_note(k, n, a, r, 0); __atomic_sub_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL); return r
static __attribute__((noinline)) uint64_t fo_hook_6(HS_ARGS)       // cerrar el puerto
{
    FO_IN(FO_ACLOSE); sn_lock(); sn_port *p = sn_find((int32_t)a1, false); if (p) p->h = 0; if (sn_src == (uint32_t)a1) sn_src = 0; if (fo_port == (int32_t)a1) fo_port = 0; __atomic_store_n(&sn_lk, 0, __ATOMIC_RELEASE);
    uint64_t r = hs_f[FO_FIRST + FO_ACLOSE].real(a1, a2, a3, a4, a5, a6); FO_OUT(FO_ACLOSE);
}
static __attribute__((noinline)) uint64_t fo_hook_7(HS_ARGS)       // (lista de { puerto, bloque }, cuantos)
{
    typedef struct { int32_t h; uint32_t pad; const void *d; } one; FO_IN(FO_AOUTS); one own[4]; uint32_t c = (uint32_t)a2; uint64_t to = a1;
    if (c && c <= 4 && !(a1 & 7) && vr_can(a1, c * sizeof(one), VR_RD, NULL)) {
        int32_t h[4]; const void *d[4]; for (uint32_t i = 0; i < c; i++) { own[i] = ((const one *)a1)[i]; h[i] = own[i].h; d[i] = own[i].d; }
        if (!fo_port && c == 1) fo_port_open(h[0], 1024, 48000, 7);      // T6a: el juego lo abre antes de que este el gancho. Formato visto igual en las dos sesiones; sin esto, 17 s callado y sin los sonidos sueltos
        uint32_t q = sn_tap(c, h, d); if (q) { for (uint32_t i = 0; i < c; i++) if (q >> i & 1) own[i].d = sn_zero; to = (uint64_t)own; }
    }
    uint64_t r = hs_f[FO_FIRST + FO_AOUTS].real(to, a2, a3, a4, a5, a6); FO_OUT(FO_AOUTS);
}
static __attribute__((noinline)) uint64_t fo_hook_17(HS_ARGS)      // (puerto, objeto): deja de existir
{
    FO_IN(FO_OUNRES); fo_olock(); fo_obj *o = fo_get((uint32_t)a2, false); if (o) o->used = false; fo_ofree(); uint64_t r = hs_f[FO_FIRST + FO_OUNRES].real(a1, a2, a3, a4, a5, a6); FO_OUT(FO_OUNRES);
}
static __attribute__((noinline)) uint64_t fo_hook_18(HS_ARGS)      // (puerto, objeto, cuantos, atributos)
{
    FO_IN(FO_OSET); fo_set((uint32_t)a2, a4, (uint32_t)a3); uint64_t r = hs_f[FO_FIRST + FO_OSET].real(a1, a2, a3, a4, a5, a6); FO_OUT(FO_OSET);
}
static void fo_izq_summary(void);
static void fo_summary(void) { mw_s("    sonido_3D: puerto="); mw_x((uint32_t)fo_port); mw_s(" bloques_de_objetos="); mw_u(fo_mixed); mw_s(" sin_sitio="); mw_u(fo_full); mw_s(" ilegibles="); mw_u(fo_badpcm); mw_s(" | arma: mando="); mw_x((uint32_t)fo_pad); mw_s(" preguntas="); mw_u(fo_trk_n); mw_s(" contestadas="); mw_u(fo_gun_n); mw_s(" en_la_mano="); mw_u(fo_hand_n); mw_s(" manos="); mw_u(hd_n); mw_s(" malas="); mw_u(hd_bad); mw_s(" cambios_de_mando="); mw_u(hd_swaps); mw_c('\n'); fo_izq_summary(); }
