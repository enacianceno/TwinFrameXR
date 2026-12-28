// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// sonido.h: copia el sonido del juego y lo envia a la Quest sin comprimir, 48 kHz estereo de 16 bits (v1.30). Lo incluye hookslots.h con CADENA.
//
// - El juego entrega bloques a sceAudioOutOutput u Outputs. Antes de llamar a la real se mezclan a estereo en memoria propia. La real recibe lo
//   mismo de siempre: la TV suena igual. Si la Quest pide silencio, recibe un bloque de ceros propio; los datos del juego no se tocan nunca.
// - Se envia desde el hilo de red, detras de la cabeza. Nada se copia ni se envia si la Quest no lo pide o no esta.
// - Si el puerto se abrio antes de poner los ganchos no se conoce su formato: se deduce de los canales, del ritmo y de los propios datos.
// Firmas, puertos y formatos: shadPS4 audioout.h (solo la interfaz).
#pragma once
#ifdef FARPOINT      // farpoint_sonido.h: los sonidos sueltos (3D) se suman al fondo de 8 canales
static void fo_objs(int32_t h, uint32_t n);
#endif
#define SN_FIRST 108
#define SN_N     6
enum { SN_OPEN, SN_CLOSE, SN_OUT, SN_OUTS, SN_VOL, SN_STATE };
#define SN_RING  16384u              // muestras estereo: 341 ms
#define SN_PORTS 12
typedef struct { int32_t h; uint32_t len, fmt, chan, calls, silent, bad, miss; bool known;
#ifdef AC7
    uint32_t seen, isint; float d1a, d1b, d2, d8;      // para averiguar los canales
#endif
    int32_t vol[8]; uint64_t from, last; float peak; } sn_port;   // fmt: 0-2, 6 enteros de 16 bits; 3-5, 7 decimales
static sn_port sn_p[SN_PORTS]; static uint32_t sn_np;
static int16_t sn_ring[SN_RING][2]; static volatile uint32_t sn_w, sn_seq, sn_at_pos; static volatile uint64_t sn_at_us; static uint32_t sn_r;
static uint32_t sn_sent, sn_err, sn_skip, sn_muted, sn_blocks, sn_open_n; static volatile uint32_t sn_lk, sn_src;
static float sn_mix[2048][2]; static const uint8_t sn_zero[2048 * 8 * 4] __attribute__((aligned(256)));
static bool sn_want(void) { return hs_faking() && (cad_flags & CAD_F_AUDIO) && cad_alive(hs.now_us()); }
static uint32_t sn_chans(uint32_t fmt) { return fmt == 0 || fmt == 3 ? 1 : fmt == 1 || fmt == 4 ? 2 : 8; }
static bool sn_float(uint32_t fmt) { return (fmt >= 3 && fmt <= 5) || fmt == 7; }
static void sn_say(const sn_port *p, const char *what)
{
    hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "SONIDO "); tx_s(&x, what); tx_s(&x, " puerto="); tx_x(&x, (uint32_t)p->h); tx_s(&x, " muestras="); tx_u(&x, p->len); tx_s(&x, " canales="); tx_u(&x, p->chan);
    tx_s(&x, p->known ? sn_float(p->fmt) ? " formato=decimal\n" : " formato=16bits\n" : " formato=?\n"); hs.emit_now(x.b, x.n);
}
#ifdef AC7
// v0.7, Ace Combat 7: el juego suena por varios puertos a la vez (AC7_vr4: 8 canales de 256, 2 de 512 y 2 de 256), cada uno en su hilo. La consola los
// suma para la TV; con un solo puerto al mando solo salia uno. Aqui se suman igual: manda el de mas canales y los demas esperan en una cola corta.
#define SN_Q 8192u
typedef struct { int16_t s[SN_Q][2]; uint32_t w, r; bool run; float top; } sn_queue;
static sn_queue sn_q[SN_PORTS]; static uint32_t sn_cut, sn_over; static uint64_t sn_lv;
static int16_t sn_s16(float x);
static void sn_push(sn_queue *q, uint32_t n, uint32_t room)
{
    if (q->w - q->r + n > room + 2048 || q->w - q->r + n > SN_Q) { q->r = q->w; if (q->run) sn_over++; q->run = false; }      // se atraso demasiado: se empieza de nuevo
    for (uint32_t i = 0; i < n; i++) { q->s[(q->w + i) % SN_Q][0] = sn_s16(sn_mix[i][0]); q->s[(q->w + i) % SN_Q][1] = sn_s16(sn_mix[i][1]); }
    q->w += n;
}
// Suma n muestras de la cola a la mezcla. Entra subiendo y, si se acaba, sale bajando: sin chasquidos.
static void sn_pull(sn_queue *q, uint32_t n, uint32_t room)
{
    uint32_t c = q->w - q->r; bool in = false, out = false;
    if (!q->run) { if (c < room) return; q->run = in = true; }
    if (c < 2 * n && c < room / 2) { out = true; if (c > n) c = n; } else c = n;
    for (uint32_t i = 0; i < c; i++) { float g = in ? (float)(i + 1) / (float)c : out ? (float)(c - 1 - i) / (float)c : 1.f; g /= 32767.f; const int16_t *f = q->s[(q->r + i) % SN_Q]; sn_mix[i][0] += (float)f[0] * g; sn_mix[i][1] += (float)f[1] * g; }
    q->r += c; if (out) { q->r = q->w; q->run = false; sn_cut++; }
}
#endif
static sn_port *sn_find(int32_t h, bool add)
{
    for (uint32_t i = 0; i < sn_np; i++) if (sn_p[i].h == h) return &sn_p[i];
    if (!add) return NULL;
    sn_port *p = NULL; for (uint32_t i = 0; i < sn_np && !p; i++) if (!sn_p[i].h) p = &sn_p[i];
    if (!p) { if (sn_np >= SN_PORTS) return NULL; p = &sn_p[sn_np++]; }
    uint8_t *z = (uint8_t *)p; for (size_t i = 0; i < sizeof *p; i++) z[i] = 0;
    p->h = h; for (int i = 0; i < 8; i++) p->vol[i] = 32768;
#ifdef AC7
    sn_queue *q = &sn_q[p - sn_p]; q->r = q->w; q->run = false; q->top = 0;
#endif
    return p;
}
#ifdef AC7
// v0.8: cuantos canales lleva de verdad un puerto que no vimos abrir. sceAudioOutGetPortState dice los de la SALIDA (la TV: 2), no los del puerto: en
// AC7_vr4 y vr5 se leyo como estereo uno de 8 y sono agudo y roto. El sonido cambia poco de una muestra a la siguiente del mismo canal: la distancia (1, 2
// u 8) a la que menos cambia es el numero de canales. Se suma durante 8 bloques con sonido, o 64 si no esta claro; si ni asi, se empieza otra vez: antes callar que sonar roto. 0: no se sabe.
static uint32_t sn_count(sn_port *p, const void *d, bool fl)
{
    const float *f = (const float *)d; const int16_t *q = (const int16_t *)d; uint32_t n = p->len; float a = 0, b = 0, c = 0, e = 0, m = 0, x[9];
    if (p->isint != (fl ? 1u : 2u)) { p->isint = fl ? 1 : 2; p->seen = 0; p->d1a = p->d1b = p->d2 = p->d8 = 0; }
#define SN_V(i) (fl ? f[i] : (float)q[i] / 32768.f)
#define SN_D(k) (x[k] > x[0] ? x[k] - x[0] : x[0] - x[k])
    for (uint32_t i = 0; i + 8 < n; i++) { for (uint32_t k = 0; k < 9; k++) x[k] = SN_V(i + k); m += x[0] < 0 ? -x[0] : x[0]; if (i & 1) b += SN_D(1); else a += SN_D(1); c += SN_D(2); e += SN_D(8); }
    if (!(m > 1e-3f * (float)n) || !(m < 8.f * (float)n)) return 0;      // casi callado: no dice nada
    p->d1a += a / m; p->d1b += b / m; p->d2 += c / m; p->d8 += e / m; p->seen++;
    float s = p->d2 < p->d8 ? p->d2 : p->d8, l = p->d2 < p->d8 ? p->d8 : p->d2; if (p->seen < 8 || (l < 1.5f * s && p->seen < 64)) return 0;
    if (l < 1.2f * s) { p->seen = 0; p->d1a = p->d1b = p->d2 = p->d8 = 0; return 0; }
    uint32_t ch = p->d8 < p->d2 ? 8 : 2; a = p->d1a; b = p->d1b; if (ch == 2 && a + b < .7f * p->d2 && a < 1.25f * b && b < 1.25f * a) ch = 1;      // en uno solo, todos los pasos son iguales
    hs_txt t; t.n = 0; tx_t(&t, hs.now_us()); tx_s(&t, "SONIDO CANALES puerto="); tx_x(&t, (uint32_t)p->h); tx_s(&t, " -> "); tx_u(&t, ch); tx_s(&t, " cambio_medio_x1000: a_1="); tx_u(&t, (uint32_t)((a + b) * 1000.f / (float)p->seen)); tx_s(&t, " a_2="); tx_u(&t, (uint32_t)(p->d2 * 1000.f / (float)p->seen));
    tx_s(&t, " a_8="); tx_u(&t, (uint32_t)(p->d8 * 1000.f / (float)p->seen)); tx_s(&t, " bloques="); tx_u(&t, p->seen); tx_c(&t, '\n'); hs.emit_now(t.b, t.n);
    return ch;
}
#endif
// Deduce lo que falta de un puerto abierto antes de que llegaramos. Mientras no este claro no se envia nada.
static bool sn_guess(sn_port *p, const void *d, uint64_t t)
{
    if (p->known) return true;
#ifdef AC7
    p->chan = 2;                                                     // provisional: lo dicen los datos, mas abajo
#else
    if (!p->chan) {
        uint32_t st[8] = { 0 }; hs_fn f = hs_f[SN_FIRST + SN_STATE].real; if (!f || (int32_t)f((uint64_t)(uint32_t)p->h, (uint64_t)st, 0, 0, 0, 0) < 0) return false;
        uint32_t c = st[0] >> 16 & 255; if (c != 1 && c != 2 && c != 8) return false;
        p->chan = c;
    }
#endif
    if (p->calls == 32) p->from = t;
    if (p->calls < 160) return false;                                // 128 bloques: a 48 kHz dicen cuantas muestras lleva cada uno
    if (!p->len) { uint32_t n = (uint32_t)((t - p->from) * 48 / 1000 / (p->calls - 32)); p->len = (n + 128) / 256 * 256; if (!p->len || p->len > 2048) { p->len = 0; p->calls = 0; return false; } }
    // Decimales: casi todas las palabras de 32 bits son numeros de tamano normal. Enteros de 16 bits leidos asi salen repartidos por todos los tamanos.
    const uint32_t *w = (const uint32_t *)d; uint32_t n = p->len * p->chan / 2, ok = 0, all = 0;      // la mitad: cabe en los dos casos
    if (((uint64_t)d & 3) || !vr_can((uint64_t)d, n * 4ull, VR_RD, NULL)) return false;
    for (uint32_t i = 0; i < n; i++) if (w[i] & 0x7fffffffu) { uint32_t e = w[i] >> 23 & 255; all++; ok += e >= 100 && e <= 129; }      // 2^-27 .. 8
    if (all < 64) return false;
    bool fl = ok * 10 > all * 9; if (!fl && ok * 10 > all * 6) return false;      // dudoso: se espera a otro bloque
#ifdef AC7
    uint32_t ch = sn_count(p, d, fl); if (!ch) return false;
    p->chan = ch;
#endif
    p->fmt = p->chan == 1 ? fl ? 3 : 0 : p->chan == 2 ? fl ? 4 : 1 : fl ? 5 : 2; p->known = true; sn_say(p, "deducido"); return true;
}
// Suma un bloque a la mezcla. 8 canales: izquierda, derecha, centro, graves (no se usa, como al reducir en una TV) y cuatro de los lados.
static void sn_add(sn_port *p, const void *d)
{
    uint32_t c = p->chan, n = p->len; bool fl = sn_float(p->fmt); float v[8], pk = 0; const float *f = (const float *)d; const int16_t *s = (const int16_t *)d;
    for (uint32_t i = 0; i < 8; i++) v[i] = (float)p->vol[i] / 32768.f;
    for (uint32_t i = 0; i < n; i++) {
        float x[8] = { 0 }; for (uint32_t k = 0; k < c; k++) { x[k] = (fl ? *f++ : (float)*s++ / 32768.f) * v[k]; if (!(x[k] > -8.f && x[k] < 8.f)) x[k] = 0; }
        float l, r; if (c == 1) l = r = x[0]; else { l = x[0]; r = x[1]; if (c == 8) { l += .7071f * (x[2] + x[4] + x[6]); r += .7071f * (x[2] + x[5] + x[7]); } }
        sn_mix[i][0] += l; sn_mix[i][1] += r; float a = l < 0 ? -l : l, b = r < 0 ? -r : r; if (a > pk) pk = a; if (b > pk) pk = b;
    }
    p->peak = pk; p->silent = pk > 1e-5f ? 0 : p->silent + 1;
}
static int16_t sn_s16(float x) { x *= 32767.f; return (int16_t)(x > 32767.f ? 32767 : x < -32767.f ? -32767 : x < 0 ? x - .5f : x + .5f); }
static bool sn_eligible(int32_t h) { uint32_t t = (uint32_t)h >> 16 & 255; return h > 0 && t <= 1; }      // principal y musica; nunca voz del chat ni altavoz del mando
// Si no se consigue saber el formato, se apunta una vez lo que se ve, para prepararlo despues. No se guarda sonido: solo 8 palabras.
static void sn_odd(const sn_port *p, const void *d)
{
    uint32_t st[8] = { 0 }, w[8] = { 0 }; hs_fn f = hs_f[SN_FIRST + SN_STATE].real; int32_t e = f ? (int32_t)f((uint64_t)(uint32_t)p->h, (uint64_t)st, 0, 0, 0, 0) : -1;
    if (!((uint64_t)d & 3) && vr_can((uint64_t)d, 32, VR_RD, NULL)) for (int i = 0; i < 8; i++) w[i] = ((const uint32_t *)d)[i];
    hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "SONIDO NO RECONOCIDO puerto="); tx_x(&x, (uint32_t)p->h); tx_s(&x, " muestras="); tx_u(&x, p->len); tx_s(&x, " canales="); tx_u(&x, p->chan); tx_s(&x, " estado="); tx_x(&x, (uint32_t)e); tx_c(&x, ':'); tx_x(&x, st[0]); tx_s(&x, " datos=");
    for (int i = 0; i < 8; i++) { tx_x(&x, w[i]); tx_c(&x, ' '); } tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
}
// En cada entrega. h y d: puertos y bloques. Devuelve cuales se pueden silenciar en la TV (bit por puerto).
static uint32_t sn_tap(uint32_t n, const int32_t *h, const void *const *d)
{
    uint32_t quiet = 0, len = 0; uint64_t t = hs.now_us();
#ifdef AC7
    for (int k = 0; __atomic_exchange_n(&sn_lk, 1, __ATOMIC_ACQUIRE); k++) { if (k == 20) return 0; hs.sleep_us(50); }      // varios hilos de sonido: se espera al otro, 1 ms como mucho (un bloque dura 5)
#else
    if (__atomic_exchange_n(&sn_lk, 1, __ATOMIC_ACQUIRE)) return 0;      // otro hilo de sonido esta dentro: este bloque no se copia; nadie espera
#endif
    bool on = sn_want(); sn_port *use[8]; const void *ud[8]; uint32_t m = 0;
    for (uint32_t i = 0; i < n && i < 32; i++) {
        if (!sn_eligible(h[i]) || !d[i]) continue;
        sn_port *p = sn_find(h[i], true); if (!p) continue;
        if (p->last && t - p->last > 1000000 && !p->known) p->calls = 0;
        p->calls++; p->last = t;
        if (!sn_guess(p, d[i], t)) { if (++p->miss == 2000 || p->miss == 40000) sn_odd(p, d[i]); continue; }
        if (!vr_can((uint64_t)d[i], (uint64_t)p->len * p->chan * (sn_float(p->fmt) ? 4 : 2), VR_RD, NULL)) { p->bad++; continue; }
        if (cad_flags & CAD_F_MUTE) quiet |= 1u << i;
#ifdef AC7
        if (m < 8) { ud[m] = d[i]; use[m++] = p; }
#else
        if (m < 8 && (!len || p->len == len)) { len = p->len; ud[m] = d[i]; use[m++] = p; }
#endif
    }
#ifdef AC7
    if (on && m) {
        sn_port *s = sn_src ? sn_find((int32_t)sn_src, false) : NULL; if (s && (!s->known || hs_since(t, s->last) > 100000)) s = NULL;
        for (uint32_t i = 0; i < m; i++) if (!s || use[i]->chan > s->chan) s = use[i];
        if (sn_src != (uint32_t)s->h) { sn_src = (uint32_t)s->h; sn_queue *q = &sn_q[s - sn_p]; q->r = q->w; q->run = false; sn_say(s, "manda"); }
        for (uint32_t pass = 0; pass < 2; pass++) for (uint32_t i = 0; i < m; i++) {      // primero las colas; al final, el que manda
            sn_port *p = use[i]; if ((p == s) != (pass == 1)) continue;
            len = p->len; for (uint32_t k = 0; k < len; k++) sn_mix[k][0] = sn_mix[k][1] = 0;
            sn_add(p, ud[i]); sn_queue *q = &sn_q[p - sn_p]; if (p->peak > q->top) q->top = p->peak;
            if (!pass) { sn_push(q, len, len + s->len + 1024); continue; }
#ifdef FARPOINT
            fo_objs(p->h, len);
#endif
            for (uint32_t k = 0; k < sn_np; k++) if (&sn_p[k] != s && sn_p[k].h && sn_p[k].known) sn_pull(&sn_q[k], len, sn_p[k].len + len + 1024);
            uint32_t w = sn_w; for (uint32_t k = 0; k < len; k++) { int16_t *o = sn_ring[(w + k) % SN_RING]; o[0] = sn_s16(sn_mix[k][0]); o[1] = sn_s16(sn_mix[k][1]); }
            __atomic_add_fetch(&sn_seq, 1, __ATOMIC_SEQ_CST); sn_at_pos = w; sn_at_us = t; __atomic_add_fetch(&sn_seq, 1, __ATOMIC_SEQ_CST);
            __atomic_store_n(&sn_w, w + len, __ATOMIC_RELEASE); sn_blocks++;
        }
    }
#else
    if (on && m) {
        // Un solo reloj: el del puerto que manda. Otro que llegue por separado solo lo releva si aquel calla o desaparece medio segundo.
        sn_port *s = NULL; bool mine = false; for (uint32_t i = 0; i < m; i++) mine |= (uint32_t)use[i]->h == sn_src;
        if (sn_src) s = sn_find((int32_t)sn_src, false);
        for (uint32_t i = 0; i < len; i++) sn_mix[i][0] = sn_mix[i][1] = 0;
        for (uint32_t i = 0; i < m; i++) sn_add(use[i], ud[i]);
        if (!mine) { bool dead = !s || hs_since(t, s->last) > 500000 || (s->silent * s->len > 24000 && use[0]->silent == 0); if (dead) { sn_src = (uint32_t)use[0]->h; mine = true; } }
        if (mine) {
            uint32_t w = sn_w; for (uint32_t i = 0; i < len; i++) { int16_t *o = sn_ring[(w + i) % SN_RING]; o[0] = sn_s16(sn_mix[i][0]); o[1] = sn_s16(sn_mix[i][1]); }
            __atomic_add_fetch(&sn_seq, 1, __ATOMIC_SEQ_CST); sn_at_pos = w; sn_at_us = t; __atomic_add_fetch(&sn_seq, 1, __ATOMIC_SEQ_CST);
            __atomic_store_n(&sn_w, w + len, __ATOMIC_RELEASE); sn_blocks++;
        }
    }
#endif
    __atomic_store_n(&sn_lk, 0, __ATOMIC_RELEASE);
    if (!on) quiet = 0;                                                  // sin la Quest, la TV suena siempre
    if (quiet) sn_muted++;
    return quiet;
}
// Hilo de red, despues de escuchar la cabeza. Como mucho 4 trozos por vuelta. Cada trozo sale dos veces, la segunda 16 ms despues: una perdida suelta no se oye.
static void sn_pk(uint32_t pos)
{
    static uint8_t b[sizeof(cad_snd_pkt) + CAD_SND_N * 4]; cad_snd_pkt *h = (cad_snd_pkt *)b; uint32_t p0, s; uint64_t t0; int guard = 0;
    do { s = __atomic_load_n(&sn_seq, __ATOMIC_ACQUIRE); p0 = sn_at_pos; t0 = sn_at_us; __atomic_thread_fence(__ATOMIC_ACQUIRE); } while (((s & 1) || s != sn_seq) && ++guard < 1000);
    h->magic = CAD_MAGIC_A; h->pos = pos; h->key = CAD_KEY; h->t_us = t0 + (uint64_t)((int64_t)(int32_t)(pos - p0) * 1000000 / 48000); h->n = CAD_SND_N; h->rsv = 0; h->sent = sn_sent;
    for (uint32_t i = 0; i < CAD_SND_N; i++) { int16_t *o = (int16_t *)(b + sizeof *h) + i * 2; const int16_t *q = sn_ring[(pos + i) % SN_RING]; o[0] = q[0]; o[1] = q[1]; }
    if (cad.send(b, sizeof b, cad_ip, cad_portn) < 0) sn_err++; else sn_sent++;
}
static void sn_send(void)
{
    static uint32_t first; uint32_t w = __atomic_load_n(&sn_w, __ATOMIC_ACQUIRE);
    if (!cad.send || !sn_want()) { first = sn_r = w; return; }
#ifdef AC7
    // Cada medio minuto, lo mas fuerte que ha sonado por cada puerto (1000 = tope). No se guarda sonido.
    if (hs_since(hs.now_us(), sn_lv) > 30000000) {
        sn_lv = hs.now_us(); hs_txt x; x.n = 0; tx_t(&x, sn_lv); tx_s(&x, "SONIDO NIVELES manda="); tx_x(&x, sn_src);
        for (uint32_t i = 0; i < sn_np && i < 6; i++) { tx_c(&x, ' '); tx_x(&x, (uint32_t)sn_p[i].h); tx_c(&x, '='); if (sn_p[i].known) tx_u(&x, (uint32_t)(sn_q[i].top * 1000.f)); else tx_c(&x, '?'); sn_q[i].top = 0; }
        tx_s(&x, " cortes="); tx_u(&x, sn_cut); tx_s(&x, " atrasos="); tx_u(&x, sn_over); tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
    }
#endif
    if (w - sn_r > 4096) { sn_skip++; first = sn_r = w - 512; }          // 85 ms de atraso: se salta lo viejo
#ifdef AC7
    // v0.9: una tercera copia 43 ms despues (AC7_vr6: rafagas de perdidas de la WiFi mas largas que 16 ms). La Quest descarta las repetidas; cuesta 1,6 Mbit/s.
    for (int k = 0; k < 4 && w - sn_r >= CAD_SND_N; k++) { sn_pk(sn_r); if (sn_r - first >= 3 * CAD_SND_N) sn_pk(sn_r - 3 * CAD_SND_N); if (sn_r - first >= 8 * CAD_SND_N) sn_pk(sn_r - 8 * CAD_SND_N); sn_r += CAD_SND_N; }
#else
    for (int k = 0; k < 4 && w - sn_r >= CAD_SND_N; k++) { sn_pk(sn_r); if (sn_r - first >= 3 * CAD_SND_N) sn_pk(sn_r - 3 * CAD_SND_N); sn_r += CAD_SND_N; }
#endif
}
// --- ganchos: siempre se llama a la real, con su misma respuesta ---
#define SN_IN(k) __atomic_add_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL); __atomic_add_fetch(&hs_f[SN_FIRST + (k)].calls, 1, __ATOMIC_RELAXED); hs_fn real = hs_f[SN_FIRST + (k)].real
#define SN_END __atomic_sub_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL); return r
static void sn_lock(void) { for (int i = 0; i < 1000 && __atomic_exchange_n(&sn_lk, 1, __ATOMIC_ACQUIRE); i++) hs.sleep_us(50); }
static __attribute__((noinline)) uint64_t sn_hook_open(HS_ARGS)      // (usuario, tipo, indice, muestras, frecuencia, formato)
{
    SN_IN(SN_OPEN); uint64_t r = real(a1, a2, a3, a4, a5, a6); int32_t h = (int32_t)r;
    if (sn_eligible(h)) {
        sn_lock(); sn_port *p = sn_find(h, true), c; if (p) { p->len = (uint32_t)a4; p->fmt = (uint32_t)a6 & 255; p->chan = sn_chans(p->fmt); p->known = p->fmt < 8 && p->len && p->len <= 2048 && !(p->len & 255) && (uint32_t)a5 == 48000; c = *p; }
        __atomic_store_n(&sn_lk, 0, __ATOMIC_RELEASE); sn_open_n++; if (p) sn_say(&c, "abierto");
        hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "SONIDO pedido: tipo="); tx_u(&x, (uint32_t)a2); tx_s(&x, " muestras="); tx_u(&x, (uint32_t)a4); tx_s(&x, " frecuencia="); tx_u(&x, (uint32_t)a5); tx_s(&x, " parametro="); tx_x(&x, (uint32_t)a6); tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
    }
    SN_END;
}
static __attribute__((noinline)) uint64_t sn_hook_close(HS_ARGS)
{
    SN_IN(SN_CLOSE); sn_lock(); sn_port *p = sn_find((int32_t)a1, false); if (p) p->h = 0; if (sn_src == (uint32_t)a1) sn_src = 0; __atomic_store_n(&sn_lk, 0, __ATOMIC_RELEASE);
    uint64_t r = real(a1, a2, a3, a4, a5, a6); SN_END;
}
static __attribute__((noinline)) uint64_t sn_hook_out(HS_ARGS)        // (puerto, bloque)
{
    SN_IN(SN_OUT); int32_t h = (int32_t)a1; const void *d = (const void *)a2; if (sn_tap(1, &h, &d)) a2 = (uint64_t)sn_zero;
    uint64_t r = real(a1, a2, a3, a4, a5, a6); SN_END;
}
static __attribute__((noinline)) uint64_t sn_hook_outs(HS_ARGS)       // (lista de { puerto, bloque }, cuantos)
{
    typedef struct { int32_t h; uint32_t pad; const void *d; } one; SN_IN(SN_OUTS); one own[25]; uint32_t n = (uint32_t)a2;
    if (n && n <= 25 && !(a1 & 7) && vr_can(a1, n * sizeof(one), VR_RD, NULL)) {
        int32_t h[25]; const void *d[25]; for (uint32_t i = 0; i < n; i++) { own[i] = ((const one *)a1)[i]; h[i] = own[i].h; d[i] = own[i].d; }
        uint32_t q = sn_tap(n, h, d); if (q) { for (uint32_t i = 0; i < n; i++) if (q >> i & 1) own[i].d = sn_zero; a1 = (uint64_t)own; }
    }
    uint64_t r = real(a1, a2, a3, a4, a5, a6); SN_END;
}
static __attribute__((noinline)) uint64_t sn_hook_vol(HS_ARGS)        // (puerto, canales, volumenes[8])
{
    SN_IN(SN_VOL); uint64_t r = real(a1, a2, a3, a4, a5, a6);
    if ((int32_t)r >= 0 && sn_eligible((int32_t)a1) && !(a3 & 3) && vr_can(a3, 32, VR_RD, NULL)) {
        sn_lock(); sn_port *p = sn_find((int32_t)a1, true); if (p) for (int i = 0; i < 8; i++) { int32_t v = ((const int32_t *)a3)[i]; if (((uint32_t)a2 >> i & 1) && v >= 0 && v <= 32768) p->vol[i] = v; }
        __atomic_store_n(&sn_lk, 0, __ATOMIC_RELEASE);
    }
    SN_END;
}
static __attribute__((noinline)) uint64_t sn_hook_state(HS_ARGS) { SN_IN(SN_STATE); uint64_t r = real(a1, a2, a3, a4, a5, a6); SN_END; }
#define SN_HOOKS , sn_hook_open, sn_hook_close, sn_hook_out, sn_hook_outs, sn_hook_vol, sn_hook_state
static void sn_summary(void)
{
    mw_s("    sonido: bloques="); mw_u(sn_blocks); mw_s(" paquetes="); mw_u(sn_sent); mw_s(" errores_envio="); mw_u(sn_err); mw_s(" saltos="); mw_u(sn_skip); mw_s(" silenciados_en_TV="); mw_u(sn_muted); mw_s(" abiertos_a_la_vista="); mw_u(sn_open_n); mw_s(" manda="); mw_x(sn_src); mw_c('\n');
    for (uint32_t i = 0; i < sn_np; i++) { const sn_port *p = &sn_p[i]; mw_s("    sonido_puerto "); mw_x((uint32_t)p->h); mw_s(": entregas="); mw_u(p->calls); mw_s(" muestras="); mw_u(p->len); mw_s(" canales="); mw_u(p->chan); mw_s(" formato="); if (p->known) mw_u(p->fmt); else mw_c('?');
        mw_s(" volumen="); mw_u((uint64_t)p->vol[0]); mw_c('/'); mw_u((uint64_t)p->vol[1]); mw_s(" ilegibles="); mw_u(p->bad); mw_c('\n'); }
}
