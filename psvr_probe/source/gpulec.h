// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// gpulec.h: niveles 6 a 8 (v1.34). La GPU de la PS4 lee la imagen de cada ojo donde el juego la dibujo y la deja comprimida en ETC2. Lo incluye hookslots.h con CADENA.
//
// - Sin copia previa: la orden lee la textura del juego con su propio descriptor y solo escribe en memoria NUESTRA.
// - Cuando: al entregar el juego la imagen, con su etiqueta puesta (la GPU la escribe al acabar el dibujo; T2o: puesta en 3105 de 3105 entregas).
//   El ojo izquierdo en esa entrega y el derecho, de la MISMA imagen, en la siguiente: una orden por fotograma, que es lo que se midio en T2o.
//   El juego repinta esa imagen a los 25 ms o mas (T2o). No se envia ninguna orden pasados 21 ms, y si acaba despues de 24,5 la imagen se tira.
// - Mientras hay una orden en marcha md_busy esta apuntado: si el juego sale de la VR, md_quit espera antes de dejarle devolver esa memoria.
// - Se para del todo (y se sigue en el nivel 5, con el procesador): orden de mas de 20 ms, tres de mas de 8, reloj imposible, escritura fuera
//   de sitio, o si los bloques que se repasan con el procesador no corresponden a la imagen.
// El nucleo, los registros y las ordenes son los de gpujob.h (T2n y T2o). Nuevo: descriptor del juego, filtro lineal y COMPUTE_START_X/Y
//   (Mesa radv_emit_dispatch_packets: sin FORCE_START_AT_000 los tamanos del DISPATCH son finales, no cantidades).
#pragma once
#define GL_RING   0u
#define GL_RPTR   0x8000u
#define GL_RECS   0x9000u
#define GL_CODE   0x10000u
#define GL_CODE2  0x18000u           // el programa de dos capas
#define GL_OUT    0x20000u
#define GL_OUTSZ  0x80000u           // el centro sin reducir ocupa mas: 288 bloques de paso, 160 filas
#define GL_OUTER  0x60000u
#define GL_GUARD  0x7F000u
#define GL_MEM    (GL_OUT + 4 * GL_OUTSZ)
#define GL_SEND_US 21000ull
#ifndef GL_DONE_US
#define GL_DONE_US 24500ull
#endif
#ifdef AC7
#define GL_NEXT_US 1000ull           // AC7: cada orden tarda 0,6 ms; el ojo derecho sale en cuanto acaba el izquierdo, antes de que el juego reuse la imagen
#else
#define GL_NEXT_US 18000ull          // si no llega la entrega siguiente, el ojo derecho sale aqui
#endif
#ifdef AC7
#define GL_SHIP2_US 17500ull         // se lee pronto, pero sus paquetes salen a la hora de siempre: el WiFi necesita ese hueco
#define GL_WAITING 3u                // el otro ojo de la misma imagen ya espera siempre: solo se da prisa si llega la siguiente
#else
#define GL_WAITING 2u
#endif
#define GL_REST_US 600ull
#ifdef AC7
#define GL_OPEN_US 1500000ull         // la cola propia se abre a este tiempo de la primera imagen de verdad
#else
#define GL_OPEN_US 3000000ull
#endif
#define GL_LABEL_US 3000ull
// v1.37: envio repartido. Antes cada ojo salia en 5 ms (16 paquetes cada 0,6) y luego nada en 11: golpes que llenan la cola del WiFi.
// Ahora sus paquetes van seguidos durante 14 ms como mucho, y nunca mas de 8,5 ms sobre lo que se tardaba antes.
#define GL_SPAN_US 14000u
#define GL_MORE_US 8500u
static volatile uint32_t gl_spread = 1;
static uint32_t gl_span(uint32_t n) { uint32_t was = (n + 15) / 16 * (uint32_t)GL_REST_US, s = was + GL_MORE_US; return s < GL_SPAN_US ? s : was > GL_SPAN_US ? was : GL_SPAN_US; }
// - v1.34m: la primera imagen que se lee en cada nivel va sola. Antes, su apunte queda sincronizado en el disco; despues se escribe el resultado
//   y solo si salio bien se siguen leyendo. Mientras tanto se envia el nivel 5. Lo escribe el hilo de observacion: el juego no espera al disco.
enum { GL_OFF, GL_READY, GL_WAIT, GL_DEAD };
enum { GG_IDLE, GG_ASK, GG_GO, GG_RUN };
static const char *gl_name(uint32_t w) { static const char *n[] = { "NINGUNO", "SIN_COLA", "ORDEN_TARDE", "ORDENES_LENTAS", "RELOJ_MAL", "FUERA_DE_SITIO", "NO_ES_LA_IMAGEN", "SIN_COMPROBAR" }; return n[w < 8 ? w : 0]; }
static uint64_t gl_mem; static volatile uint32_t gl_state, gl_lock_v, gl_why, gl_vqid; static uint32_t gl_seq, gl_slow, gl_maperr, gl_first = 1;
static struct { cad_slot *s; uint64_t tex[2], label, t0; uint32_t w3, next, n, sent; } gl_job;      // next: ojo que toca enviar (2 = ninguno)
static volatile uint64_t gl_sent_at; static uint32_t gl_half; static bool gl_hang; static uint64_t gl_dead_at;
static volatile uint32_t gl_q_w, gl_q_r, gl_ship; static struct { cad_slot *s; uint32_t half, us; uint64_t tex, t0; uint32_t pitch, swap; } gl_q[8];
static uint64_t gl_ticks[CAD_TOP + 1], gl_tmax[CAD_TOP + 1]; static uint32_t gl_n[CAD_TOP + 1], gl_seen, gl_skip, gl_miss, gl_ck, gl_ckbad;
static volatile uint32_t gl_gst; static uint32_t gl_pass, gl_glev, gl_gtry, gl_g0[3], gl_gtex[4]; static uint64_t gl_gaddr[2], gl_gat;
#ifdef AC7
#include "etc2ui_gcn.h"
#define GL_RSRC1UI ((ETC2UI_GCN_VGPRS - 1) / 4 | (ETC2UI_GCN_SGPRS - 1) / 8 << 6 | 0xF0u << 12 | 1u << 21)
_Static_assert(sizeof etc2_gcn <= GL_CODE2 - GL_CODE && sizeof etc2ui_gcn <= GL_OUT - GL_CODE2, "codigo");
#define GL_UI cad_top
#else
#define GL_UI 0u
#endif
#ifdef AC7
#define GL_SGN 8u
static struct { uint32_t w, h, p, pass; } gl_sg[GL_SGN]; static uint32_t gl_sgn, gl_sgr;      // tamanos ya comprobados
#define GL_PASS gl_sg[gl_gsig].pass
#define CAD_MEANWHILE 2u             // mientras se comprueba: un nivel que el procesador hace de sobra, tambien con dos capas
#else
#define GL_PASS gl_pass
#define CAD_MEANWHILE CAD_LEVELS
#endif
static uint32_t gl_gsig, gl_signow, gl_gui, gl_uinow;     // v0.5: el programa de dos capas tiene su propia primera lectura comprobada
static bool gl_try(void) { return !__atomic_exchange_n(&gl_lock_v, 1, __ATOMIC_ACQUIRE); }
static void gl_free(void) { __atomic_store_n(&gl_lock_v, 0, __ATOMIC_RELEASE); }
static bool gl_ready(void) { uint32_t s = gl_state; return s == GL_READY || s == GL_WAIT; }
#ifdef AC7
static bool gl_off(void) { return gl_state == GL_OFF; }
#endif
static void gl_kill(uint32_t why)
{
    if (gl_state == GL_DEAD) return;
    gl_why = why; __atomic_store_n(&gl_state, GL_DEAD, __ATOMIC_SEQ_CST);
    hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "GPU DETENIDA: "); tx_s(&x, gl_name(why)); tx_s(&x, " orden="); tx_u(&x, gl_seq); tx_s(&x, ". Se sigue en el nivel 5\n"); hs.emit_now(x.b, x.n);
}
static uint64_t gl_out(const cad_slot *s, uint32_t half) { return gl_mem + GL_OUT + ((uint32_t)(s - cad_sl) * 2 + half) * GL_OUTSZ; }
static uint32_t *gl_go(uint32_t *w, const uint32_t *t, const cad_slot *s, uint32_t e, uint64_t out, uint32_t sw, uint32_t sh, uint32_t gx, uint32_t gy, uint32_t gw, uint32_t gh)
{
    uint32_t base = 0u - (gy * 8 * (sw / 4) + gx * 8);               // la primera fila de la zona, al principio de la salida
    w = gj_reg(w, 0x204, 3, (const uint32_t[]){ gx, gy, 0 });
#ifdef AC7
    (void)base; const cad_ui *u = &s->u; union { float f; uint32_t u; } f[6]; bool on = u->on != 0; f[0].f = u->a[e]; f[1].f = u->b[e]; f[2].f = u->va; f[3].f = u->vb; if (!on) { f[0].f = f[2].f = 0; f[1].f = f[3].f = 1; } f[4].f = s->sa[e]; f[5].f = s->sb;
    const uint32_t t4 = t[4] >> 13, p2 = on ? (u->pitch & ~CAD_THIN) - 1 : t4;      // sin segunda capa, sus datos son los de la escena y el modo 3 no la usa
    w = gj_reg(w, 0x240, 16, (const uint32_t[]){ t[0], t[2], on ? (t[3] & ~0xfffu) | (u->w3 & 0xfff) : t[3], t4 | p2 << 14 | (on ? u->mode : 3) << 28, (uint32_t)out, (uint32_t)(out >> 32), (t[1] & 255) | (on ? (uint32_t)(u->addr >> 40) & 255 : t[1] & 255) << 8 | (on && u->part ? e + 1 : 0) << 16,
        sw / 4 | (sh / 4) << 10 | gx << 20 | gy << 26, on ? (uint32_t)(u->addr >> 8) : t[0], on ? (u->w - 1) | (u->h - 1) << 14 : t[2], f[0].u, f[1].u, f[2].u, f[3].u, f[4].u, f[5].u });
#else
    (void)s; (void)e;
    w = gj_reg(w, 0x240, 16, (const uint32_t[]){ t[0], t[1], t[2], t[3], t[4], 0, 0, 0, 0x92u, 0, 0x500000u, 0, (uint32_t)out, (uint32_t)(out >> 32), sw | sh << 16, base });
#endif
    *w++ = 0xC0031500u; *w++ = gx + gw; *w++ = gy + gh; *w++ = 1; *w++ = 0x41u; return w;
}
static uint32_t gl_build(uint32_t *b, const cad_geo *g, const cad_slot *s, uint32_t e, uint64_t tex, uint32_t pitch, uint32_t w3, uint64_t out, uint64_t rec, uint64_t seq, bool first)
{
    uint32_t *w = gj_eop(b, rec, 3, 0, GJ_EOP); uint64_t code = gl_mem + GL_CODE; uint32_t r1 = GJ_RSRC1;
#ifdef AC7
    code = gl_mem + GL_CODE2; r1 = GL_RSRC1UI; const uint32_t tw = s->tw, th = s->th;
#else
    const uint32_t tw = g->w, th = g->h;
#endif
    const uint32_t t[5] = { (uint32_t)(tex >> 8), (uint32_t)(tex >> 40) | 10u << 20, (tw - 1) | (th - 1) << 14, (pitch & CAD_THIN ? 0x90E00000u : 0x90A00000u) | (w3 & 0xfff), ((pitch & ~CAD_THIN) - 1) << 13 };
    // Siempre se descartan las caches de lectura: el juego acaba de dibujar esa imagen.
    *w++ = 0xC0055800u; *w++ = first ? 0x28C00000u : 0x08C00000u; *w++ = 0xffffffffu; *w++ = 0xffu; *w++ = 0; *w++ = 0; *w++ = 0xAu;
    w = gj_reg(w, 0x215, 3, (const uint32_t[]){ 0x170u, 0xffffffffu, 0xffffffffu }); w = gj_reg(w, 0x207, 3, (const uint32_t[]){ 8, 8, 1 });
    w = gj_reg(w, 0x20c, 2, (const uint32_t[]){ (uint32_t)(code >> 8), (uint32_t)(code >> 40) }); w = gj_reg(w, 0x212, 2, (const uint32_t[]){ r1, GJ_RSRC2 });
    const cad_zone *o = &g->z[0], *c = &g->z[1];
    w = gl_go(w, t, s, e, out + GL_OUTER, o->nx, o->ny, 0, 0, (o->nx / 4u + 7) / 8, (o->ny / 4u + 7) / 8);
    w = gl_go(w, t, s, e, out, g->vw, g->vh, g->gx[e], g->gy, c->nx / 32u, c->ny / 32u);
    w = gj_eop(gj_eop(w, rec + 8, 3, 0, GJ_EOPCS), rec + 16, 2, seq, GJ_EOPCS);
    uint32_t used = (uint32_t)(w - b), left = GJ_SLOT_DW - used;
    *w++ = 0xC0001000u | (left - 2) << 16; for (uint32_t i = 1; i < left; i++) *w++ = 0;
    return used;
}
static void gl_drop(void) { cad_slot *s = gl_job.s; if (s) { s->frame = 0; s->bad = 1; cad_aborts++; cad_s[s->g.level].n++; cad_s[s->g.level].late++; } gl_job.s = NULL; gl_job.next = 2; __atomic_store_n(&cad_st, CD_IDLE, __ATOMIC_SEQ_CST); }
// Con el cerrojo. Envia el ojo que toca si la imagen sigue siendo legible.
static void gl_send(uint64_t t)
{
    if (!gl_job.s || gl_job.next > 1 || gl_state != GL_READY) return;
    cad_slot *s = gl_job.s; uint32_t e = gl_job.next;
    __atomic_add_fetch(&md_busy, 1, __ATOMIC_SEQ_CST);
    // La etiqueta: escrita por la GPU al acabar el dibujo; a cero, el juego ya puede estar usando esa imagen otra vez. md_go: sigue en la VR.
    if (!__atomic_load_n(&md_go, __ATOMIC_SEQ_CST) || hs_since(t, gl_job.t0) > GL_SEND_US) { __atomic_sub_fetch(&md_busy, 1, __ATOMIC_SEQ_CST); gl_miss++; gl_drop(); return; }
#ifdef AC7      // AC7_vr1: esta etiqueta vale 0 en 298 de 300 lecturas; se le da un margen y se sigue
    if (!e && !*(volatile uint64_t *)gl_job.label && hs_since(t, gl_job.t0) < GL_LABEL_US) {
#else
    if (!e && !*(volatile uint64_t *)gl_job.label) {
#endif
        __atomic_sub_fetch(&md_busy, 1, __ATOMIC_SEQ_CST); return; }      // aun se esta dibujando: se vuelve a mirar
    uint32_t seq = ++gl_seq, slot = (seq - 1) % (GJ_RING_DW / GJ_SLOT_DW); gj_rec *r = (gj_rec *)(gl_mem + GL_RECS) + seq % 64; r->t0 = r->t1 = r->label = 0;
    gl_build((uint32_t *)gl_mem + slot * GJ_SLOT_DW, &s->g, s, e, gl_job.tex[e], s->pitch, gl_job.w3, gl_out(s, e), (uint64_t)r, seq, gl_first); gl_first = 0;
    gl_half = e; gl_job.next = e + 1; gl_sent_at = t; __atomic_store_n(&gl_state, GL_WAIT, __ATOMIC_SEQ_CST);
    md_put(EV_JOB, s->g.level, seq); __asm__ volatile("mfence");
    hs_f[GN_FIRST + GN_DING].real(gl_vqid, (slot + 1) * GJ_SLOT_DW % GJ_RING_DW, 0, 0, 0, 0);
}
static bool gl_guards(uint64_t o) { for (uint32_t i = 0; i < 64; i++) if (((volatile uint64_t *)(o + GL_GUARD))[i] != 0xC0DEC0DEC0DEC0DEull) return false; return true; }
// Cualquier hilo: ha terminado la orden? toca el ojo derecho?
static void gl_poll(void)
{
    if (!gl_mem || !gl_vqid || !gl_try()) return;
    uint64_t t = hs.now_us();
    if (gl_hang && (((const gj_rec *)(gl_mem + GL_RECS) + gl_seq % 64)->label == gl_seq || hs_since(t, gl_sent_at) > 500000)) { gl_hang = false; __atomic_sub_fetch(&md_busy, 1, __ATOMIC_SEQ_CST); }
    if (gl_state == GL_WAIT) {
        const gj_rec *r = (const gj_rec *)(gl_mem + GL_RECS) + gl_seq % 64; bool end = r->label == gl_seq; uint64_t us = hs_since(t, gl_sent_at); cad_slot *s = gl_job.s;
        if (!end) { if (us > GJ_LATE_US) { gl_kill(2); gl_hang = true; gl_drop(); } }      // ya no se espera su resultado, pero la memoria sigue apuntada hasta que acabe de verdad
        else {
            uint64_t k = r->t1 - r->t0; uint32_t l = s->g.level; bool good = __atomic_load_n(&md_go, __ATOMIC_SEQ_CST) && hs_since(t, gl_job.t0) <= GL_DONE_US;
            __atomic_sub_fetch(&md_busy, 1, __ATOMIC_SEQ_CST);
            if (!r->t0 || r->t1 < r->t0 || k > 0xffffffffull) { gl_kill(4); gl_drop(); }
            else if (!gl_guards(gl_out(s, gl_half))) { gl_kill(5); gl_drop(); }
            else {
                gl_n[l]++; gl_ticks[l] += k; if (k > gl_tmax[l]) gl_tmax[l] = k;
                if (us > gl_seen) gl_seen = (uint32_t)us;
                md_put(EV_JOBC, (uint32_t)(r->t0 >> 32), (uint32_t)r->t0); md_put(EV_JOBT, l, (uint32_t)k); __atomic_store_n(&gl_state, GL_READY, __ATOMIC_SEQ_CST);
                if (us > GJ_SLOW_US && ++gl_slow >= 3) gl_kill(3);
                if (!good || gl_state == GL_DEAD) { gl_miss += !good; gl_drop(); }
                else {
                    uint32_t i = gl_q_w & 7; gl_q[i].s = s; gl_q[i].half = gl_half; gl_q[i].tex = gl_job.tex[gl_half]; gl_q[i].t0 = gl_job.t0; gl_q[i].pitch = s->pitch; gl_q[i].swap = cad_swap; gl_q[i].us = (uint32_t)hs_since(t, gl_job.t0);
                    __atomic_add_fetch(&s->busy, 1, __ATOMIC_SEQ_CST); __atomic_store_n(&gl_q_w, gl_q_w + 1, __ATOMIC_RELEASE);
                    if (gl_half) { gl_job.s = NULL; __atomic_store_n(&cad_st, CD_IDLE, __ATOMIC_SEQ_CST); }
                }
            }
        }
    }
    if (gl_job.s && gl_state == GL_READY && (gl_job.next == 0 || hs_since(t, gl_job.t0) >= GL_NEXT_US)) gl_send(t);
    if (gl_job.s && gl_state == GL_DEAD) gl_drop();
    gl_free();
}
// Hilo del juego, en cada entrega, antes de cad_frame: sale el ojo derecho de la imagen anterior.
static void gl_turn(uint64_t t)
{
    if (!gl_job.s) return;
    gl_poll(); if (!gl_try()) return;
    if (gl_job.s && gl_job.next == 1) gl_send(t);
    gl_free();
}
static bool gl_start(cad_slot *s, uint64_t t, uint64_t a, uint64_t b, uint32_t w3)
{
    if (!gl_try()) { gl_skip++; return false; }
    bool ok = gl_state == GL_READY && !gl_job.s && cad_lab;
    if (ok) { gl_job.s = s; gl_job.tex[0] = a; gl_job.tex[1] = b; gl_job.label = cad_lab; gl_job.t0 = t; gl_job.w3 = w3; gl_job.next = 0; __atomic_store_n(&cad_st, CD_GPU, __ATOMIC_SEQ_CST); gl_send(hs.now_us()); } else gl_skip++;
    gl_free(); return ok;
}
// Hilo del juego: nivel con el que se lee esta imagen.
static uint32_t gl_gate(uint32_t l, uint64_t a, uint64_t b, uint32_t pitch, uint32_t w, uint32_t h, uint32_t w3)
{
#ifdef AC7
    // v0.6: la primera lectura de cada tamano, en cada nivel, tambien va sola y comprobada.
    if (l < CAD_GPU) return l;
    uint32_t k = 0; while (k < gl_sgn && !(gl_sg[k].w == w && gl_sg[k].h == h && gl_sg[k].p == pitch)) k++;
    if (k == gl_sgn && gl_gst == GG_IDLE) { if (gl_sgn < GL_SGN) k = gl_sgn++; else k = gl_sgr++ % GL_SGN; gl_sg[k].w = w; gl_sg[k].h = h; gl_sg[k].p = pitch; gl_sg[k].pass = 0; }
    if (k == gl_sgn) { gl_signow = ~0u; return CAD_MEANWHILE; }
    gl_signow = k; gl_pass = gl_sg[k].pass;
#endif
    gl_uinow = GL_UI; if (l < CAD_GPU || gl_pass >> (l + 16 * GL_UI) & 1) return l;
    uint32_t s = __atomic_load_n(&gl_gst, __ATOMIC_ACQUIRE);
    if (s == GG_IDLE) { gl_glev = l; gl_gui = GL_UI; gl_gsig = gl_signow; gl_gtry = 0; gl_gaddr[0] = a; gl_gaddr[1] = b; gl_gtex[0] = pitch; gl_gtex[1] = w; gl_gtex[2] = h; gl_gtex[3] = w3; __atomic_store_n(&gl_gst, GG_ASK, __ATOMIC_RELEASE); }
    else if (s == GG_GO && gl_glev == l && gl_gui == GL_UI && gl_gsig == gl_signow) { gl_g0[0] = gl_seq; gl_g0[1] = gl_ck; gl_g0[2] = gl_ckbad; gl_gat = hs.now_us(); __atomic_store_n(&gl_gst, GG_RUN, __ATOMIC_RELEASE); return l; }
    return CAD_MEANWHILE;
}
// Hilo de observacion: apuntes en disco, sin pasar por la memoria de los tramos minimos.
static void gl_note(uint64_t t)
{
    static bool told; hs_txt x; x.n = 0; tx_t(&x, t); uint32_t s = __atomic_load_n(&gl_gst, __ATOMIC_ACQUIRE);
    if (s == GG_ASK) {
        tx_s(&x, "ANTES de la primera lectura real: nivel="); tx_u(&x, gl_glev - 1); tx_s(&x, " orden="); tx_u(&x, gl_seq + 1); tx_s(&x, " izq="); tx_x(&x, (uint32_t)(gl_gaddr[0] >> 32)); tx_c(&x, ':'); tx_x(&x, (uint32_t)gl_gaddr[0]); tx_s(&x, " der="); tx_x(&x, (uint32_t)(gl_gaddr[1] >> 32)); tx_c(&x, ':'); tx_x(&x, (uint32_t)gl_gaddr[1]);
        tx_s(&x, " tamano="); tx_u(&x, gl_gtex[1]); tx_c(&x, 'x'); tx_u(&x, gl_gtex[2]); tx_s(&x, " paso="); tx_u(&x, gl_gtex[0]); tx_s(&x, " canales="); tx_x(&x, gl_gtex[3]); tx_s(&x, gl_gui ? " DOS_CAPAS" : ""); tx_c(&x, '\n'); hs.disk(x.b, x.n);
        __atomic_store_n(&gl_gst, GG_GO, __ATOMIC_RELEASE); return;
    }
    if (s == GG_GO && (cad_wire(cad_level_now) != gl_glev || gl_uinow != gl_gui || gl_gsig != gl_signow)) { __atomic_store_n(&gl_gst, GG_IDLE, __ATOMIC_RELEASE); return; }      // se cambio de nivel antes de leer nada
    if (s == GG_RUN) {
        bool dead = gl_state == GL_DEAD; if (!dead && (hs_since(t, gl_gat) < 100000 || gl_job.s || gl_q_r != __atomic_load_n(&gl_q_w, __ATOMIC_ACQUIRE))) return;
        uint32_t n = gl_seq - gl_g0[0], c = gl_ck - gl_g0[1], b = gl_ckbad - gl_g0[2]; const char *w = "BIEN";
        if (dead) w = "MAL, se sigue en el nivel 5";
        else if (n < 2 || c < 8) { if (++gl_gtry < 20) { __atomic_store_n(&gl_gst, GG_GO, __ATOMIC_RELEASE); return; } w = "NO SE PUDO COMPROBAR, se sigue en el nivel 5"; gl_kill(7); }
        else if (b * 4 > c) { w = "NO COINCIDE, se sigue en el nivel 5"; gl_kill(6); }
        else GL_PASS |= 1u << (gl_glev + 16 * gl_gui);
        const gj_rec *r = (const gj_rec *)(gl_mem + GL_RECS) + gl_seq % 64;
        tx_s(&x, "DESPUES de la primera lectura real: nivel="); tx_u(&x, gl_glev - 1); tx_s(&x, gl_gui ? " DOS_CAPAS" : ""); tx_s(&x, " -> "); tx_s(&x, w); tx_s(&x, " ordenes="); tx_u(&x, n); tx_s(&x, " intentos="); tx_u(&x, gl_gtry + 1); tx_s(&x, " bloques_repasados="); tx_u(&x, c); tx_s(&x, " distintos="); tx_u(&x, b);
        tx_s(&x, " ciclos="); tx_u(&x, r->t1 > r->t0 ? r->t1 - r->t0 : 0); tx_s(&x, " vista_us="); tx_u(&x, gl_seen); tx_s(&x, " motivo="); tx_s(&x, gl_name(gl_why)); tx_c(&x, '\n'); hs.disk(x.b, x.n);
        __atomic_store_n(&gl_gst, GG_IDLE, __ATOMIC_RELEASE); told |= gl_state == GL_DEAD; return;
    }
    if (gl_state == GL_DEAD && !told) { told = true; tx_s(&x, "GPU PARADA (apunte en disco): "); tx_s(&x, gl_name(gl_why)); tx_s(&x, " ordenes="); tx_u(&x, gl_seq); tx_c(&x, '\n'); hs.disk(x.b, x.n); }
}
// Repaso con el procesador: el punto que debio leer la GPU, con el mismo filtro.
static void gl_px(uint64_t tex, uint32_t pitch, uint32_t swap, uint32_t w, uint32_t h, float u, float v, float *o)
{
    float x = u * (float)w - .5f, y = v * (float)h - .5f; if (x < 0) x = 0; if (y < 0) y = 0; uint32_t X = (uint32_t)x, Y = (uint32_t)y; float fx = x - (float)X, fy = y - (float)Y; uint8_t c[4][16];
    for (int i = 0; i < 4; i++) { uint32_t a = X + (i & 1), b = Y + (uint32_t)(i >> 1); if (a >= w) a = w - 1; if (b >= h) b = h - 1; __m128i m = _mm_stream_load_si128((__m128i *)(tex + (cad_at(a, b, pitch) & ~15u))); _mm_storeu_si128((__m128i *)c[i], m); for (int k = 0; k < 4; k++) c[i][k] = c[i][(cad_at(a, b, pitch) & 15) + (uint32_t)k]; }
    for (int k = 0; k < 3; k++) { int j = swap ? 2 - k : k; o[k] = ((float)c[0][j] * (1 - fx) + (float)c[1][j] * fx) * (1 - fy) + ((float)c[2][j] * (1 - fx) + (float)c[3][j] * fx) * fy; }
}
#ifdef AC7
static void gl_top(const cad_ui *t, uint32_t e, uint32_t swap, float u, float v, float *o)      // la segunda capa encima, con el mismo filtro
{
    float p = t->a[e] + t->b[e] * u, r = t->va + t->vb * v; if (p < (t->part && e ? .5f : 0.f) || p > (t->part && !e ? .5f : 1.f) || r < 0 || r > 1.f) return;
    float x = p * (float)t->w - .5f, y = r * (float)t->h - .5f, m[4] = { 0, 0, 0, 0 }; if (x < 0) x = 0; if (y < 0) y = 0; uint32_t X = (uint32_t)x, Y = (uint32_t)y; float fx = x - (float)X, fy = y - (float)Y;
    for (uint32_t i = 0; i < 4; i++) {
        uint32_t a = X + (i & 1), b = Y + (i >> 1), at; if (a >= t->w) a = t->w - 1; if (b >= t->h) b = t->h - 1; at = cad_at(a, b, t->pitch); uint8_t c[16]; _mm_storeu_si128((__m128i *)c, _mm_stream_load_si128((__m128i *)(t->addr + (at & ~15u))));
        float k = (i & 1 ? fx : 1 - fx) * (i >> 1 ? fy : 1 - fy); for (uint32_t j = 0; j < 4; j++) m[j] += k * (float)c[(at & 15) + (swap && j < 3 ? 2 - j : j)];
    }
    for (int j = 0; j < 3; j++) { r = (t->mode == 1 ? m[j] * m[3] / 255.f : m[j]) + o[j] * (t->mode == 2 ? 1.f : 1.f - m[3] / 255.f); o[j] = r > 255.f ? 255.f : r; }
}
#endif
#ifdef AC7
#define GL_TW s->tw
#define GL_TH s->th
#define GL_TU(x) (s->sa[e] + s->sb * (x))
#else
#define GL_TW g->w
#define GL_TH g->h
#define GL_TU(x) (x)
#endif
static float gl_err(const e2_v *c, uint32_t a, uint32_t b) { uint8_t d[48]; float s = 0; e2_dec(a, b, d); for (int i = 0; i < 16; i++) { const uint8_t *p = d + ((i & 3) * 4 + (i >> 2)) * 3; s += e2_abs(c[i].r - p[0]) + e2_abs(c[i].g - p[1]) + e2_abs(c[i].b - p[2]); } return s / 48.f; }
static void gl_look(uint32_t i, uint32_t many)
{
    static uint32_t rnd = 12345; cad_slot *s = gl_q[i].s; const cad_geo *g = &s->g; uint32_t e = gl_q[i].half; const uint32_t *out = (const uint32_t *)gl_out(s, e);
    __atomic_add_fetch(&md_busy, 1, __ATOMIC_SEQ_CST);
    for (uint32_t n = 0; n < many; n++) {
        if (!__atomic_load_n(&md_go, __ATOMIC_SEQ_CST) || hs_since(hs.now_us(), gl_q[i].t0) > GL_DONE_US) break;
        rnd = rnd * 1664525u + 1013904223u; uint32_t bx = (rnd >> 8) % (g->z[1].nx / 4u), by = (rnd >> 20) % (g->z[1].ny / 4u), at = by * (g->vw / 4u) + bx, X = g->gx[e] * 32u + bx * 4, Y = g->gy * 32u + by * 4; e2_v c[16]; uint32_t a, b;
        for (uint32_t k = 0; k < 16; k++) { float o[3]; gl_px(gl_q[i].tex, gl_q[i].pitch, gl_q[i].swap, GL_TW, GL_TH, GL_TU(((float)(X + (k >> 2)) + .5f) / (float)g->vw), ((float)(Y + (k & 3)) + .5f) / (float)g->vh, o);
#ifdef AC7
            if (s->u.on) gl_top(&s->u, e, gl_q[i].swap, ((float)(X + (k >> 2)) + .5f) / (float)g->vw, ((float)(Y + (k & 3)) + .5f) / (float)g->vh, o);
#endif
            c[k] = e2_mk(o[0], o[1], o[2]); }
        e2_block(c, &a, &b); gl_ck++; gl_ckbad += gl_err(c, out[at * 2], out[at * 2 + 1]) > gl_err(c, a, b) * 1.5f + 3.f;
    }
    __atomic_sub_fetch(&md_busy, 1, __ATOMIC_SEQ_CST);
    if (gl_ck >= 32 && gl_ckbad * 4 > gl_ck) gl_kill(6);
}
// Hilos de lectura: recoge lo que dejo la GPU, lo ordena por paquetes y lo envia repartido (o de 16 en 16 cada 0,6 ms si gl_spread es 0), sin retener a ningun hilo. true: ha hecho algo.
#define GL_IQ(s, e) iq_ey[(s) - cad_sl][e].on
static bool gl_work(void)
{
    static uint32_t pos, end, from0, even; static uint64_t last, begin;      // end 0: media imagen nueva
    gl_poll();
    if (gl_q_r == __atomic_load_n(&gl_q_w, __ATOMIC_ACQUIRE) || __atomic_exchange_n(&gl_ship, 1, __ATOMIC_ACQUIRE)) return false;
    uint32_t wq = __atomic_load_n(&gl_q_w, __ATOMIC_ACQUIRE); uint64_t tn = hs.now_us(); uint32_t due = end;
    if (end && even && wq - gl_q_r < GL_WAITING) { uint32_t n = end - from0; uint64_t k = hs_since(tn, begin) * n / gl_span(n) + 1; if (k < n) due = from0 + (uint32_t)k; }      // si ya espera el otro ojo, lo que quede sale ya
    bool did = gl_q_r != wq && (!end || (even ? due > pos : hs_since(tn, last) >= GL_REST_US));
#ifdef AC7
    if (did && !end && gl_q[gl_q_r & 7].half && wq - gl_q_r < 2 && hs_since(tn, gl_q[gl_q_r & 7].t0) < GL_SHIP2_US) did = false;
#endif
    if (did) {
        uint32_t i = gl_q_r & 7, e = gl_q[i].half; cad_slot *s = gl_q[i].s; const cad_geo *g = &s->g; const uint64_t *o = (const uint64_t *)gl_out(s, e); cad_stat *c = &cad_s[g->level]; bool fin = false;
        if (!end) {
            gl_look(i, gl_gst == GG_RUN ? 16 : gl_ck < 256 ? 4 : 1);
            if (s->bad || gl_state == GL_DEAD) fin = true;
            else {
                for (uint32_t r = 0; r < g->nrows; r++) { const cad_row *q = &g->row[r]; if (q->eye != e) continue; const uint64_t *from = q->zone ? o + q->y * (g->vw / 4u) : o + GL_OUTER / 8 + q->y * (g->z[0].nx / 4u) + q->b0; 
                    for (uint32_t k = 0; k < q->n; k++) s->blk[q->base + k] = from[k]; }
                s->h.read_us = gl_q[i].us; pos = e ? g->half / CAD_BLKS : 0; end = e ? cad_count(g) : g->half / CAD_BLKS;
                iq_build(s, e); if (GL_IQ(s, e)) { pos = 0; end = iq_total(s, e); }
                from0 = pos; begin = hs.now_us(); even = gl_spread; due = even ? pos + 1 : end;
            }
        }
        if (!fin) {
            uint32_t to = pos + 16 < due ? pos + 16 : due; last = hs.now_us();
            if (GL_IQ(s, e)) iq_ship(s, e, pos, to); else
            cad_ship(s, pos, to, 32, 0); pos = to;
            if (pos >= end) {
                uint32_t us = (uint32_t)hs_since(hs.now_us(), gl_q[i].t0); fin = true;
                if (e) { c->n++; c->read += gl_q[i].us; if (gl_q[i].us > c->max) c->max = gl_q[i].us; c->age += us; md_put(EV_CADR, g->level, gl_q[i].us); md_put(EV_CADS, s->h.headseq, us); cad_sent_fr++; }
            }
        }
        if (fin) { end = 0; __atomic_sub_fetch(&s->busy, 1, __ATOMIC_SEQ_CST); __atomic_store_n(&gl_q_r, gl_q_r + 1, __ATOMIC_RELEASE); }
    }
    __atomic_store_n(&gl_ship, 0, __ATOMIC_RELEASE); return did;
}
static __attribute__((unused)) void gl_prepare(void)       // antes de fingir
{
    for (uint32_t i = 0; i < sizeof etc2_gcn / 4; i++) ((uint32_t *)(gl_mem + GL_CODE))[i] = etc2_gcn[i];
#ifdef AC7
    for (uint32_t i = 0; i < sizeof etc2ui_gcn / 4; i++) ((uint32_t *)(gl_mem + GL_CODE2))[i] = etc2ui_gcn[i];
#endif
    for (uint32_t k = 0; k < 4; k++) for (uint32_t i = 0; i < 64; i++) ((uint64_t *)(gl_mem + GL_OUT + k * GL_OUTSZ + GL_GUARD))[i] = 0xC0DEC0DEC0DEC0DEull;
}
// Hilo de observacion: abre la cola propia, como en T2n y T2o, solo si la app sabe leer estos niveles.
static void gl_tick(uint64_t t)
{
    static uint32_t tried; if (!gl_mem || tried || !hs_faking() || !vr_real_first || hs_since(t, vr_real_first) < GL_OPEN_US || !(cad_flags & CAD_F_GPU)) return;
    tried = 1; hs_fn map = hs_f[GN_FIRST + GN_MAP].real; uint32_t busy = 1u << 1, pipe = 99; int left = 3;
    for (uint32_t i = 1; i < 64; i++) if (gn_queues >> i & 1) busy |= 1u << ((i - 1) / 8);
    if (gj_avoid < 7) busy |= 1u << gj_avoid;
    if (map && hs_f[GN_FIRST + GN_DING].real) for (int p = 6; p >= 0 && left; p--) {
        if (busy >> p & 1) continue;
        left--; uint64_t r = map((uint64_t)p, 7, gl_mem, GJ_RING_DW, gl_mem + GL_RPTR, 0); gl_maperr = (uint32_t)r;
        if ((uint32_t)r == (uint32_t)p * 8 + 8) { pipe = (uint32_t)p; gl_vqid = (uint32_t)r; break; }
        if ((uint32_t)r != GJ_BUSY_ID) break;
    }
    hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "GPU: cola propia, tuberia="); tx_u(&x, pipe); tx_s(&x, " respuesta="); tx_x(&x, gl_maperr); tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
    if (gl_vqid) __atomic_store_n(&gl_state, GL_READY, __ATOMIC_SEQ_CST); else gl_kill(1);
}
static void gl_summary(void)
{
#ifdef AC7
    mw_s("    segunda_capa: mezcladas="); mw_u(cad_lay_n); mw_s(" no_validas="); mw_u(cad_lay_no); mw_s(" modo="); mw_u(cad_lay.mode); mw_s(" encogidas="); mw_u(cad_lay_small); mw_s(" tamanos_comprobados="); mw_u(gl_sgn); mw_s(" desconocidos="); mw_u(cad_odd_n); mw_c('\n');
#endif
    mw_s("    gpu_ojos: motivo_de_parada="); mw_s(gl_name(gl_why)); mw_s(" ordenes="); mw_u(gl_seq); mw_s(" lentas="); mw_u(gl_slow); mw_s(" vista_peor_us="); mw_u(gl_seen); mw_s(" fuera_de_tiempo="); mw_u(gl_miss); mw_s(" saltadas="); mw_u(gl_skip); mw_s(" bloques_repasados="); mw_u(gl_ck); mw_s(" distintos="); mw_u(gl_ckbad); mw_c('\n');
    for (uint32_t i = CAD_GPU; i <= CAD_TOP; i++) if (gl_n[i]) { mw_s("    gpu_nivel_"); mw_u(i - 1); mw_s(": ordenes="); mw_u(gl_n[i]); mw_s(" ciclos_media="); mw_u(gl_ticks[i] / gl_n[i]); mw_s(" ciclos_peor="); mw_u(gl_tmax[i]); mw_c('\n'); }
}
