// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// cadcomun.h: lo que comparten la PS4 y la app de la Quest en la cadena minima (T3w): paquetes, zonas de imagen y bloques.
// C puro, sin llamadas al sistema. Compresion propia y sencilla: 4x4 puntos en 8 bytes (dos colores 565 y 4 pasos entre ellos).
#pragma once
#include <stdint.h>
#include <stdbool.h>
#define CAD_PORT   9777
#define CAD_KEY    0x5133535032353132ull   // evita paquetes ajenos por error; no es seguridad: solo red local
#define CAD_MAGIC_H 0x31485150u            // "PQH1" Quest -> PS4
#define CAD_MAGIC_F 0x31465150u            // "PQF1" PS4 -> Quest
#define CAD_LEVELS 5                       // 1: 1/8 entero; 2: 1/8 y centro a 1/2; 3: 1/4 entero (288x324); 4: 1/8 y centro de 288x320 sin reducir (33 grados); 5: igual con 384x432 (43 grados)
#define CAD_FLAT   6                       // pantalla plana de las cargas: una sola imagen, a 1/4 (480x270). La elige la PS4, no se puede pedir
#define CAD_BLKS   160u                    // bloques por paquete: 1280 bytes
#define CAD_ROWS   320
#define CAD_MAXBLK 24576
#define CAD_MAXPK  192
enum { CAD_F_EXIT = 1, CAD_F_AUDIO = 2, CAD_F_MUTE = 4 };      // salir; enviar sonido; callar la TV. Bits 4-6: nivel pedido
#define CAD_MAGIC_A 0x31415150u            // "PQA1" PS4 -> Quest, sonido
#define CAD_SND_N  256u                    // muestras estereo por paquete: 5,3 ms
typedef struct { uint32_t magic, pos; uint64_t key, t_us; uint16_t n, rsv; uint32_t sent; } cad_snd_pkt;      // 32 bytes y luego 4 por muestra. pos: numero de la primera; t_us: hora de la PS4 en que el juego la entrego

typedef struct {                           // 80 bytes, 72-90 por segundo
    uint32_t magic, seq; uint64_t key, t_us; float q[4];    // giro x,y,z,w: x derecha, y arriba, se mira hacia -z
    uint32_t flags, last_frame, got, lost;                   // paquetes de imagen recibidos y perdidos, acumulados
    uint32_t frames, lat_us, rsv[4];                         // imagenes mostradas y ultimo retraso medido
} cad_head_pkt;
typedef struct {                           // 112 bytes y luego 8 por bloque
    uint32_t magic, frame; uint64_t key; uint16_t idx, count; uint8_t level, state; uint16_t blocks;
    uint32_t first, headseq; uint16_t w, h;                  // primer bloque; cabeza con que se dibujo; tamano original
    float q[4], uv[8]; uint32_t read_us, age_us, game_us, sent;   // lectura; de la entrega al envio; ritmo del juego; total de paquetes enviados
    uint32_t t0[2];                                          // hora de la PS4 en que el juego entrego la imagen: con ella la Quest cuadra el sonido
} cad_img_pkt;
typedef char cad_sz1[sizeof(cad_head_pkt) == 80 ? 1 : -1]; typedef char cad_sz2[sizeof(cad_img_pkt) == 112 ? 1 : -1];

typedef struct { uint16_t x0, y0, nx, ny, step; } cad_zone;                   // zona: origen y paso en puntos del original, nx x ny muestras
typedef struct { uint16_t y; uint8_t eye, zone; uint16_t b0, n; uint32_t base; } cad_row;   // fila de bloques: n seguidos desde b0
typedef struct { uint32_t level, w, h, nrows, nblk, nz; cad_zone z[2]; cad_row row[CAD_ROWS]; } cad_geo;

// Reparto de bloques, igual en los dos lados. Fuera del circulo que dibuja el juego (visto en T2l) no se envia nada.
static bool cad_make(cad_geo *g, uint32_t level, uint32_t w, uint32_t h, const float *uv)
{
    g->level = level; g->w = w; g->h = h; g->nrows = g->nblk = 0;
    if (level == CAD_FLAT) {
        uint32_t nx = w / 4, ny = h / 4, bw = (nx + 3) / 4, bh = (ny + 3) / 4;
        if (w <= h || w < 640 || h < 360 || w > 2048 || h > 1200) return false;
        g->nz = 1; g->z[0].x0 = g->z[0].y0 = 0; g->z[0].step = 4; g->z[0].nx = (uint16_t)nx; g->z[0].ny = (uint16_t)ny; g->z[1] = g->z[0];
        for (uint32_t j = 0; j < bh; j++) { cad_row *q = &g->row[g->nrows++]; q->y = (uint16_t)j; q->eye = 0; q->zone = 0; q->b0 = 0; q->n = (uint16_t)bw; q->base = g->nblk; g->nblk += bw; }
        return true;
    }
    if (level < 1 || level > CAD_LEVELS || w < 16 || h < 16 || w > 2048 || h > 2048) return false;
    uint32_t st = level == 3 ? 4 : 8;
    g->nz = level == 2 || level >= 4 ? 2 : 1; uint32_t cd = level == 4 ? 4 : 3, cs = level >= 4 ? 1 : 2;
    g->z[0].x0 = 0; g->z[0].y0 = 0; g->z[0].step = (uint16_t)st; g->z[0].nx = (uint16_t)(w / st); g->z[0].ny = (uint16_t)(h / st);
    uint32_t cw = (w / cd) & ~15u, ch = (h / cd) & ~15u;
    g->z[1].x0 = (uint16_t)(((w - cw) / 2) & ~7u); g->z[1].y0 = (uint16_t)(((h - ch) / 2) & ~7u); g->z[1].step = (uint16_t)cs; g->z[1].nx = (uint16_t)(cw / cs); g->z[1].ny = (uint16_t)(ch / cs);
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
