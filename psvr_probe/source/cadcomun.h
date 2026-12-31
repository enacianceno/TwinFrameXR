// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// cadcomun.h: lo que comparten la PS4 y la app de la Quest en la cadena minima (T3w): paquetes, zonas de imagen y bloques.
// C puro, sin llamadas al sistema. Compresion propia y sencilla: 4x4 puntos en 8 bytes (dos colores 565 y 4 pasos entre ellos).
#pragma once
#include <stdint.h>
#include <stdbool.h>
#define CAD_PORT   9777
#define CAD_KEY    0x5133535032353337ull   // v1.37: cambia con el formato, asi una app y un plugin de versiones distintas no se mezclan. Evita paquetes ajenos por error; no es seguridad: solo red local
#define CAD_MAGIC_H 0x31485150u            // "PQH1" Quest -> PS4
#define CAD_MAGIC_F 0x31465150u            // "PQF1" PS4 -> Quest
#define CAD_LEVELS 5                       // 1: 1/8 entero; 2: 1/8 y centro a 1/2; 3: 1/4 entero (288x324); 4: 1/8 y centro de 288x320 sin reducir (33 grados); 5: igual con 384x432 (43 grados)
#define CAD_FLAT   6                       // pantalla plana de las cargas: una sola imagen, a 1/4 (480x270). La elige la PS4, no se puede pedir
#define CAD_GPU    7                       // 7 a 10 en los paquetes son los niveles 6 a 9: centro de 55, 60, 65 y 82 grados a 5/6 de la resolucion, en ETC2, leido por la GPU (gpulec.h)
#define CAD_TOP    12                      // 11 y 12 (niveles 10 y 11), centro de 62 y 67 grados a la resolucion del juego, SIN reducir
#define CAD_RANKS  11
#define CAD_MENU   9                       // los que ensena el menu: los nuevos solo los usan los perfiles
#define CAD_BLKS   160u                    // bloques por paquete: 1280 bytes
#define CAD_ROWS   640
#define CAD_MAXBLK 66560
#define CAD_MAXPK  448
#if !defined PARTIDA || (defined AC7 && !defined FARPOINT)
#define CAD_TV      // la pantalla de la TV antes de la VR: solo Ace Combat 7 y la app
#endif
enum { CAD_F_EXIT = 1, CAD_F_AUDIO = 2, CAD_F_MUTE = 4, CAD_F_GPU = 256, CAD_F_REARM = 512, CAD_F_POS = 1024, CAD_F_TV = 2048 };      // salir; enviar sonido; callar la TV. Bits 4-7: nivel pedido. GPU: la app sabe leer los niveles 6 a 9. REARM: quitar el seguro de arranque. POS: pos trae el desplazamiento de la cabeza (v1.38)
#define CAD_MAGIC_A 0x31415150u            // "PQA1" PS4 -> Quest, sonido
#define CAD_SND_N  256u                    // muestras estereo por paquete: 5,3 ms
typedef struct { uint32_t magic, pos; uint64_t key, t_us; uint16_t n, rsv; uint32_t sent; } cad_snd_pkt;      // 32 bytes y luego 4 por muestra. pos: numero de la primera; t_us: hora de la PS4 en que el juego la entrego

typedef struct {                           // 80 bytes, 72-90 por segundo
    uint32_t magic, seq; uint64_t key, t_us; float q[4];    // giro x,y,z,w: x derecha, y arriba, se mira hacia -z
    uint32_t flags, last_frame, got, lost;                   // paquetes de imagen recibidos y perdidos, acumulados
    uint32_t frames, lat_us, queue_us; float pos[3];         // imagenes mostradas, ultimo retraso medido y cola en la red (receptor.h). pos: metros desde donde se centro la vista, mismos ejes; hasta la v1.37 iba a cero, por eso el formato no cambia
} cad_head_pkt;
typedef struct {                           // 112 bytes y luego 8 por bloque
    uint32_t magic, frame; uint64_t key; uint16_t idx, count; uint8_t level, state; uint16_t blocks;
    uint32_t first, headseq; uint16_t w, h;                  // primer bloque; cabeza con que se dibujo; tamano original
    float q[4], uv[8]; uint32_t read_us, age_us, game_us, sent;   // lectura; de la entrega al envio; ritmo del juego; total de paquetes enviados
    uint32_t t0[2];                                          // hora de la PS4 en que el juego entrego la imagen: con ella la Quest cuadra el sonido
} cad_img_pkt;
#define CAD_MAGIC_M 0x314d5150u            // "PQM1" Quest -> PS4, mandos
#define CAD_MAGIC_V 0x31565150u            // "PQV1" PS4 -> Quest, vibracion
enum { CAD_M_ON = 1, CAD_M_TOUCH = 2 };    // manda la Quest; dedo en el panel tactil
// Botones, como los da la PS4 (OpenOrbis _types/pad.h)
enum { PB_L3 = 2, PB_R3 = 4, PB_OPT = 8, PB_UP = 0x10, PB_RIGHT = 0x20, PB_DOWN = 0x40, PB_LEFT = 0x80, PB_L2 = 0x100, PB_R2 = 0x200, PB_L1 = 0x400, PB_R1 = 0x800, PB_TRI = 0x1000, PB_CIR = 0x2000, PB_CRO = 0x4000, PB_SQU = 0x8000, PB_TOUCH = 0x100000 };
#define CAD_M_BITS 0x10fffeu
typedef struct { uint32_t magic, seq; uint64_t key, t_us; uint32_t buttons; uint8_t st[4], l2, r2; uint16_t flags, tx, ty; } cad_pad_pkt;      // 40 bytes, en cada refresco: siempre el estado entero, perder uno no deja nada apretado. st: x,y izquierdo y derecho, 128 en reposo, 0 arriba
typedef struct { uint32_t magic, seq; uint64_t key; uint8_t big, small_, rsv[6]; } cad_vib_pkt;      // 24 bytes
typedef char cad_sz3[sizeof(cad_pad_pkt) == 40 ? 1 : -1]; typedef char cad_sz4[sizeof(cad_vib_pkt) == 24 ? 1 : -1];
typedef char cad_sz1[sizeof(cad_head_pkt) == 80 ? 1 : -1]; typedef char cad_sz2[sizeof(cad_img_pkt) == 112 ? 1 : -1];

typedef struct { cad_head_pkt h; cad_pad_pkt p; } cad_both_pkt;      // 120 bytes: cabeza y mandos juntos. La app lo manda dos veces, separadas 4 ms
typedef char cad_sz6[sizeof(cad_both_pkt) == 120 ? 1 : -1];
#define CAD_VER     137
#define CAD_MAGIC_D 0x31445150u            // "PQD1" Quest -> toda la red local: hay alguna PS4 con el juego?
#define CAD_MAGIC_S 0x31535150u            // "PQS1" PS4 -> Quest: en que punto esta. En respuesta a la busqueda y cada 0,5 s con la Quest conectada
typedef struct { uint32_t magic, seq; uint64_t key; uint32_t ver, rsv; } cad_find_pkt;                                   // 24 bytes
typedef struct { uint32_t magic, seq; uint64_t key; uint16_t ver; uint8_t state, spread; uint32_t vr_s, wait_s, rsv; } cad_stat_pkt;      // 32 bytes
typedef char cad_sz7[sizeof(cad_find_pkt) == 24 && sizeof(cad_stat_pkt) == 32 ? 1 : -1];
enum { CS_NONE, CS_MENU, CS_COUNT, CS_VR, CS_DONE, CS_LOCK, CS_OTHER, CS_LATE, CS_ERROR, CS_REARMED };      // nada; esperando el menu; cuenta atras (wait_s); en VR (vr_s: segundos jugados); terminada; seguro puesto; version del juego no probada; paso el plazo; fallo al preparar; seguro quitado

#define CAD_MAGIC_C 0x31435150u            // "PQC1" Quest -> PS4: la mano derecha. Solo se envia si la PS4 dice que la usa (CAD_S_HAND en rsv del estado)
#define CAD_S_HAND  1u
#define CAD_S_HAND2 2u                     // ... y tambien la izquierda: mismo paquete, con 2 sumado en on (fp-0.4)
typedef struct { uint32_t magic, seq; uint64_t key, t_us; float q[4], rel[3]; uint32_t on; } cad_hand_pkt;      // 56 bytes. q: hacia donde apunta, en los ejes de la cabeza; rel: metros desde la cabeza; on: se ve el mando
typedef char cad_sz8[sizeof(cad_hand_pkt) == 56 ? 1 : -1];

#define CAD_MAGIC_N 0x314e5150u            // "PQN1" Quest -> PS4: paquetes de una imagen que faltan y aun llegarian a tiempo
typedef struct { uint32_t magic, seq; uint64_t key; uint32_t frame, n; uint32_t bits[14]; } cad_nack_pkt;      // 80 bytes; un bit por paquete
typedef char cad_sz5[sizeof(cad_nack_pkt) == 80 && CAD_MAXPK == 14 * 32 ? 1 : -1];
typedef struct { uint16_t x0, y0, nx, ny, step; } cad_zone;                   // zona: origen y paso en puntos del original, nx x ny muestras
typedef struct { uint16_t y; uint8_t eye, zone; uint16_t b0, n; uint32_t base; } cad_row;   // fila de bloques: n seguidos desde b0
typedef struct { uint32_t level, w, h, nrows, nblk, nz; uint32_t nl, half, ctr, vw, vh, gx[2], gy; float rc[2][2][4]; cad_zone z[2]; cad_row row[CAD_ROWS]; } cad_geo;      // nl: bloques del ojo izquierdo; ctr: bloques del centro, que van los primeros de cada ojo (niveles de la GPU); half: primer bloque del derecho si va aparte (0 si no). vw, vh, gx, gy: imagen reducida y grupo donde empieza el centro. rc: ojo, zona -> x, y, ancho y alto en 0..1
static uint32_t cad_wire(uint32_t rank) { return rank < CAD_FLAT ? rank : rank + 1; }

static bool cad_is_tv(const cad_geo *g) { return g->level == CAD_FLAT && g->nz == 2; }
// Reparto de bloques, igual en los dos lados. Fuera del circulo que dibuja el juego (visto en T2l) no se envia nada.
static bool cad_make(cad_geo *g, uint32_t level, uint32_t w, uint32_t h, const float *uv)
{
    g->level = level; g->w = w; g->h = h; g->nrows = g->nblk = g->nl = g->half = g->ctr = g->vw = g->vh = 0;
    if (level == CAD_FLAT) {
        uint32_t nx = w / 4, ny = h / 4, bw = (nx + 3) / 4, bh = (ny + 3) / 4;
        if (w <= h || w < 640 || h < 360 || w > 2048 || h > 1200) return false;
#ifdef CAD_TV
        if (uv[0] > 1.5f) {      // la imagen de la TV antes de la VR, a 1/2 (960x540): cuatro partes de 1/4, cada una en su sitio (ojo: izquierda o derecha; zona: arriba o abajo)
            if ((w & 15) || (h & 7)) return false;
            g->nz = 2; for (uint32_t z = 0; z < 2; z++) { g->z[z].x0 = 0; g->z[z].y0 = (uint16_t)(z * h / 2); g->z[z].step = 2; g->z[z].nx = (uint16_t)nx; g->z[z].ny = (uint16_t)ny; }
            for (uint32_t e = 0; e < 2; e++) for (uint32_t z = 0; z < 2; z++) for (uint32_t j = 0; j < bh; j++) { cad_row *q = &g->row[g->nrows++]; q->y = (uint16_t)j; q->eye = (uint8_t)e; q->zone = (uint8_t)z; q->b0 = 0; q->n = (uint16_t)bw; q->base = g->nblk; g->nblk += bw; }
            return true;
        }
#endif
        g->nz = 1; g->z[0].x0 = g->z[0].y0 = 0; g->z[0].step = 4; g->z[0].nx = (uint16_t)nx; g->z[0].ny = (uint16_t)ny; g->z[1] = g->z[0];
        for (uint32_t j = 0; j < bh; j++) { cad_row *q = &g->row[g->nrows++]; q->y = (uint16_t)j; q->eye = 0; q->zone = 0; q->b0 = 0; q->n = (uint16_t)bw; q->base = g->nblk; g->nblk += bw; }
        return true;
    }
    if (level >= CAD_GPU && level <= CAD_TOP) {
        static const uint8_t gw[6] = { 13, 15, 16, 22, 18, 20 }, gh[6] = { 14, 15, 16, 22, 18, 20 }, div[6] = { 4, 4, 4, 8, 4, 4 };
        uint32_t k = level - CAD_GPU, cw = gw[k] * 32u, ch = gh[k] * 32u; int gy;
        g->vw = (w * 5 / 6) & ~3u; g->vh = (h * 5 / 6) & ~3u;
        if (k >= 4) { g->vw = w & ~3u; g->vh = h & ~3u; }
        if (w > 1160 || h > 1300 || g->vw < cw || g->vh < ch) return false;      // la memoria de salida esta medida para 1152x1296
        g->nz = 2; g->ctr = cw / 4 * (ch / 4); g->z[0].x0 = g->z[0].y0 = g->z[1].x0 = g->z[1].y0 = 0; g->z[0].step = div[k]; g->z[1].step = 1; g->z[0].nx = (uint16_t)((w / div[k]) & ~3u); g->z[0].ny = (uint16_t)((h / div[k]) & ~3u); g->z[1].nx = (uint16_t)cw; g->z[1].ny = (uint16_t)ch;
        gy = (int)((uv[3] * (float)g->vh - (float)ch * .5f) / 32.f + .5f); g->gy = gy < 0 ? 0 : (uint32_t)gy; while (g->gy * 32 + ch > g->vh) g->gy--;
        for (uint32_t e = 0; e < 2; e++) {
            int gx = (int)((uv[e * 4 + 2] * (float)g->vw - (float)cw * .5f) / 32.f + .5f); g->gx[e] = gx < 0 ? 0 : (uint32_t)gx; while (g->gx[e] * 32 + cw > g->vw) g->gx[e]--;
            float *o = g->rc[e][0], *c = g->rc[e][1]; o[0] = o[1] = 0; o[2] = o[3] = 1; c[0] = (float)(g->gx[e] * 32) / (float)g->vw; c[1] = (float)(g->gy * 32) / (float)g->vh; c[2] = (float)cw / (float)g->vw; c[3] = (float)ch / (float)g->vh;
            if (e) { g->nl = g->nblk; g->nblk = g->half = (g->nblk + CAD_BLKS - 1) / CAD_BLKS * CAD_BLKS; }      // el derecho empieza en su propio paquete
            uint32_t bw = g->z[0].nx / 4u, bh = g->z[0].ny / 4u; float sx = (float)w / (float)bw, sy = (float)h / (float)bh, cx = uv[e * 4 + 2] * (float)w, cy = uv[e * 4 + 3] * (float)h, r = (float)h * .5f + 2.f;
            // v1.37: primero el centro, de su fila de en medio hacia fuera; despues la vista completa. Lo ultimo es lo primero que se pierde cuando la red se llena.
            for (uint32_t n = 0, bc = ch / 4; n < bh + bc; n++) {
                uint32_t a = 0, b = cw / 4, z = n < bc, j = !z ? n - bc : n & 1 ? bc / 2 - (n + 1) / 2 : bc / 2 + n / 2;
                if (!z) { a = bw; b = 0; for (uint32_t i = 0; i < bw; i++) { float x = (float)i * sx, y = (float)j * sy, dx = cx < x ? x - cx : cx > x + sx ? cx - x - sx : 0.f, dy = cy < y ? y - cy : cy > y + sy ? cy - y - sy : 0.f; if (dx * dx + dy * dy < r * r) { if (i < a) a = i; b = i + 1; } } if (b <= a) continue; }
                if (g->nrows >= CAD_ROWS || g->nblk + b - a > CAD_MAXBLK) return false;
                cad_row *q = &g->row[g->nrows++]; q->y = (uint16_t)j; q->eye = (uint8_t)e; q->zone = (uint8_t)z; q->b0 = (uint16_t)a; q->n = (uint16_t)(b - a); q->base = g->nblk; g->nblk += b - a;
            }
        }
        return true;
    }
    if (level < 1 || level > CAD_LEVELS || w < 16 || h < 16 || w > 2048 || h > 2048) return false;
    uint32_t st = level == 3 ? 4 : 8;
    g->nz = level == 2 || level >= 4 ? 2 : 1; uint32_t cd = level == 4 ? 4 : 3, cs = level >= 4 ? 1 : 2;
    g->z[0].x0 = 0; g->z[0].y0 = 0; g->z[0].step = (uint16_t)st; g->z[0].nx = (uint16_t)(w / st); g->z[0].ny = (uint16_t)(h / st);
    uint32_t cw = (w / cd) & ~15u, ch = (h / cd) & ~15u;
    g->z[1].x0 = (uint16_t)(((w - cw) / 2) & ~7u); g->z[1].y0 = (uint16_t)(((h - ch) / 2) & ~7u); g->z[1].step = (uint16_t)cs; g->z[1].nx = (uint16_t)(cw / cs); g->z[1].ny = (uint16_t)(ch / cs);
    for (uint32_t e = 0; e < 2; e++) for (uint32_t k = 0; k < 2; k++) { const cad_zone *z = &g->z[k]; float *o = g->rc[e][k]; o[0] = (float)z->x0 / (float)w; o[1] = (float)z->y0 / (float)h; o[2] = (float)(z->nx * z->step) / (float)w; o[3] = (float)(z->ny * z->step) / (float)h; }
    for (uint32_t e = 0; e < 2; e++) for (uint32_t k = 0; k < g->nz; k++) {
        const cad_zone *z = &g->z[k]; uint32_t bw = (z->nx + 3u) / 4, bh = (z->ny + 3u) / 4; float cx = uv[e * 4 + 2] * (float)w, cy = uv[e * 4 + 3] * (float)h, r = (float)h * 0.5f + 2.f;
        for (uint32_t j = 0; j < bh; j++) {
            uint32_t a = bw, b = 0;
            for (uint32_t i = 0; i < bw; i++) {
                float s = (float)(4 * z->step), x = (float)z->x0 + (float)i * s, y = (float)z->y0 + (float)j * s;
                float dx = cx < x ? x - cx : cx > x + s ? cx - x - s : 0.f, dy = cy < y ? y - cy : cy > y + s ? cy - y - s : 0.f;
                if (dx * dx + dy * dy < r * r) { if (i < a) a = i; b = i + 1; }
            }
            if (b <= a) continue;
            if (g->nrows >= CAD_ROWS || g->nblk + b - a > CAD_MAXBLK) return false;
            cad_row *q = &g->row[g->nrows++]; q->y = (uint16_t)j; q->eye = (uint8_t)e; q->zone = (uint8_t)k; q->b0 = (uint16_t)a; q->n = (uint16_t)(b - a); q->base = g->nblk; g->nblk += b - a;
        }
    }
    return g->nblk > 0;
}
static uint32_t cad_count(const cad_geo *g) { return (g->nblk + CAD_BLKS - 1) / CAD_BLKS; }
static uint32_t cad_in(const cad_geo *g, uint32_t i)       // bloques del paquete i
{ uint32_t f = i * CAD_BLKS, end = g->half && f < g->half ? g->nl : g->nblk; return end <= f ? 0 : end - f < CAD_BLKS ? end - f : CAD_BLKS; }
static bool cad_mid(const cad_geo *g, uint32_t i)          // el paquete i lleva centro
{ uint32_t f = i * CAD_BLKS; if (g->half && f >= g->half) f -= g->half; return f < g->ctr; }
// 16 puntos R,G,B -> 8 bytes.
static uint64_t cad_enc(const uint8_t *p)
{
    int lo[3] = { 255, 255, 255 }, hi[3] = { 0, 0, 0 };
    for (int i = 0; i < 16; i++) for (int c = 0; c < 3; c++) { int v = p[i * 3 + c]; if (v < lo[c]) lo[c] = v; if (v > hi[c]) hi[c] = v; }
    // diagonal de la caja: se invierte R o B si bajan cuando sube G
    int m[3], cr = 0, cb = 0;
    for (int c = 0; c < 3; c++) m[c] = (lo[c] + hi[c]) >> 1;
    for (int i = 0; i < 16; i++) { int g = p[i * 3 + 1] - m[1]; cr += (p[i * 3] - m[0]) * g; cb += (p[i * 3 + 2] - m[2]) * g; }
    int a[3] = { lo[0], lo[1], lo[2] }, b[3] = { hi[0], hi[1], hi[2] };
    if (cr < 0) { a[0] = hi[0]; b[0] = lo[0]; }
    if (cb < 0) { a[2] = hi[2]; b[2] = lo[2]; }
    uint32_t A = (uint32_t)((a[0] * 31 + 127) / 255) << 11 | (uint32_t)((a[1] * 63 + 127) / 255) << 5 | (uint32_t)((a[2] * 31 + 127) / 255);
    uint32_t B = (uint32_t)((b[0] * 31 + 127) / 255) << 11 | (uint32_t)((b[1] * 63 + 127) / 255) << 5 | (uint32_t)((b[2] * 31 + 127) / 255);
    int d[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] }, len = d[0] * d[0] + d[1] * d[1] + d[2] * d[2]; uint32_t x = 0;
    if (len) { float k = 3.f / (float)len; for (int i = 0; i < 16; i++) { int t = (p[i * 3] - a[0]) * d[0] + (p[i * 3 + 1] - a[1]) * d[1] + (p[i * 3 + 2] - a[2]) * d[2]; int v = (int)((float)t * k + .5f); x |= (uint32_t)(v < 0 ? 0 : v > 3 ? 3 : v) << (2 * i); } }
    return (uint64_t)x << 32 | B << 16 | A;
}
static __attribute__((unused)) void cad_dec(uint64_t v, uint8_t *o, uint32_t pitch)      // 4x4 RGBA
{
    uint8_t c[4][3]; uint32_t e[2] = { (uint32_t)v & 0xffff, (uint32_t)v >> 16 };
    for (int i = 0; i < 2; i++) { uint8_t *q = c[i * 3]; q[0] = (uint8_t)((e[i] >> 11) * 255 / 31); q[1] = (uint8_t)((e[i] >> 5 & 63) * 255 / 63); q[2] = (uint8_t)((e[i] & 31) * 255 / 31); }
    for (int k = 0; k < 3; k++) { c[1][k] = (uint8_t)((2 * c[0][k] + c[3][k]) / 3); c[2][k] = (uint8_t)((c[0][k] + 2 * c[3][k]) / 3); }
    for (int i = 0; i < 16; i++) { const uint8_t *q = c[v >> (32 + 2 * i) & 3]; uint8_t *w = o + (uint32_t)(i / 4) * pitch + (i % 4) * 4; w[0] = q[0]; w[1] = q[1]; w[2] = q[2]; w[3] = 255; }
}
#include "iqtrans.h"
