// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// PS4 imitada para la laptop: dibuja una escena inventada segun la cabeza recibida, lo comprime y arma los mismos paquetes que la PS4.
#include <stddef.h>
void *memcpy(void *d, const void *s, size_t n) { char *a = d; const char *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, size_t n) { char *a = d; while (n--) *a++ = (char)c; return d; }
#include "cadcomun.h"
#include "etc2gpu.h"
int _fltused;
#define X __declspec(dllexport)
static cad_geo g; static cad_img_pkt h; static uint64_t blk[CAD_MAXBLK]; static uint32_t sent;
static void look(const uint8_t *cube, uint32_t N, const float *d, uint8_t *o)   // caras: +x -x +y -y +z -z
{
    float a[3]; for (int i = 0; i < 3; i++) a[i] = d[i] < 0 ? -d[i] : d[i];
    int m = a[0] >= a[1] && a[0] >= a[2] ? 0 : a[1] >= a[2] ? 1 : 2; float u = d[(m + 1) % 3] / a[m], v = d[(m + 2) % 3] / a[m];
    int x = (int)((u * .5f + .5f) * (float)N), y = (int)((v * .5f + .5f) * (float)N); if (x < 0) x = 0; if (y < 0) y = 0; if (x >= (int)N) x = (int)N - 1; if (y >= (int)N) y = (int)N - 1;
    const uint8_t *p = cube + (((uint32_t)(m * 2 + (d[m] < 0)) * N + (uint32_t)y) * N + (uint32_t)x) * 3; o[0] = p[0]; o[1] = p[1]; o[2] = p[2];
}
// Niveles de la GPU: filas id, id + de, ...
static void t_part(uint32_t id, uint32_t de, const uint8_t *cubes, uint32_t N, const float *uv, const float *R)
{
    for (uint32_t i = id; i < g.nrows; i += de) {
        const cad_row *r = &g.row[i]; const float *k = uv + r->eye * 4, *a = g.rc[r->eye][r->zone]; const cad_zone *z = &g.z[r->zone];
        for (uint32_t b = 0; b < r->n; b++) {
            e2_v c[16]; uint32_t w[2];
            for (uint32_t j = 0; j < 16; j++) {
                float x = a[0] + ((float)((r->b0 + b) * 4 + (j >> 2)) + .5f) / (float)z->nx * a[2], y = a[1] + ((float)(r->y * 4 + (j & 3)) + .5f) / (float)z->ny * a[3]; uint8_t p[3];
                float v[3] = { (x - k[2]) / k[0], -(y - k[3]) / k[1], -1.f }, d[3]; for (int q = 0; q < 3; q++) d[q] = R[q * 3] * v[0] + R[q * 3 + 1] * v[1] + R[q * 3 + 2] * v[2];
                look(cubes + (r->eye ? N * N * 18 : 0), N, d, p); c[j] = e2_mk(p[0], p[1], p[2]);
            }
            e2_block(c, &w[0], &w[1]); blk[r->base + b] = w[0] | (uint64_t)w[1] << 32;
        }
    }
}
X void t_rows(uint32_t id, uint32_t de, const uint8_t *cubes, uint32_t N, const float *uv, const float *q)
{
    float R[9] = { 1 - 2 * (q[1] * q[1] + q[2] * q[2]), 2 * (q[0] * q[1] - q[2] * q[3]), 2 * (q[0] * q[2] + q[1] * q[3]), 2 * (q[0] * q[1] + q[2] * q[3]), 1 - 2 * (q[0] * q[0] + q[2] * q[2]), 2 * (q[1] * q[2] - q[0] * q[3]), 2 * (q[0] * q[2] - q[1] * q[3]), 2 * (q[1] * q[2] + q[0] * q[3]), 1 - 2 * (q[0] * q[0] + q[1] * q[1]) };
    t_part(id, de, cubes, N, uv, R);
}
// Dibuja y comprime los dos ojos vistos con el giro q. Devuelve cuantos paquetes salen.
X uint32_t t_draw(const uint8_t *cubes, uint32_t N, uint32_t level, uint32_t w, uint32_t hh, const float *uv, const float *q, uint32_t frame, uint32_t headseq)
{
    if (!cad_make(&g, level, w, hh, uv)) return 0;
    float R[9] = { 1 - 2 * (q[1] * q[1] + q[2] * q[2]), 2 * (q[0] * q[1] - q[2] * q[3]), 2 * (q[0] * q[2] + q[1] * q[3]), 2 * (q[0] * q[1] + q[2] * q[3]), 1 - 2 * (q[0] * q[0] + q[2] * q[2]), 2 * (q[1] * q[2] - q[0] * q[3]), 2 * (q[0] * q[2] - q[1] * q[3]), 2 * (q[1] * q[2] + q[0] * q[3]), 1 - 2 * (q[0] * q[0] + q[1] * q[1]) };
    if (level < CAD_GPU) for (uint32_t i = 0; i < g.nrows; i++) {
        const cad_row *r = &g.row[i]; const cad_zone *z = &g.z[r->zone]; const float *k = uv + r->eye * 4;
        for (uint32_t b = 0; b < r->n; b++) {
            uint8_t p[48];
            for (uint32_t j = 0; j < 16; j++) {
                float x = ((float)z->x0 + ((float)((r->b0 + b) * 4 + (j & 3)) + .5f) * (float)z->step) / (float)w, y = ((float)z->y0 + ((float)(r->y * 4 + j / 4) + .5f) * (float)z->step) / (float)hh;
                float v[3] = { (x - k[2]) / k[0], -(y - k[3]) / k[1], -1.f }, d[3]; for (int c = 0; c < 3; c++) d[c] = R[c * 3] * v[0] + R[c * 3 + 1] * v[1] + R[c * 3 + 2] * v[2];
                look(cubes + (r->eye ? N * N * 18 : 0), N, d, p + j * 3);
            }
            blk[r->base + b] = cad_enc(p);
        }
    }
    h.magic = CAD_MAGIC_F; h.key = CAD_KEY; h.frame = frame; h.headseq = headseq; h.level = (uint8_t)level; h.state = 1; h.w = (uint16_t)w; h.h = (uint16_t)hh; h.game_us = 16683;
    for (int i = 0; i < 4; i++) h.q[i] = q[i]; for (int i = 0; i < 8; i++) h.uv[i] = uv[i];
    h.count = (uint16_t)((g.nblk + CAD_BLKS - 1) / CAD_BLKS); return h.count;
}
// Pantalla plana de las cargas: img es una imagen de 480x270 en RGB.
X uint32_t t_flat(const uint8_t *img, uint32_t frame)
{
    static const float uv[8] = { 1, 1, .5f, .5f, 1, 1, .5f, .5f }; if (!cad_make(&g, CAD_FLAT, 1920, 1080, uv)) return 0;
    for (uint32_t i = 0; i < g.nrows; i++) for (uint32_t b = 0; b < g.row[i].n; b++) {
        uint8_t p[48]; for (uint32_t j = 0; j < 16; j++) { uint32_t y = g.row[i].y * 4u + j / 4; const uint8_t *s = img + ((y > 269 ? 269 : y) * 480 + b * 4 + (j & 3)) * 3; for (int c = 0; c < 3; c++) p[j * 3 + c] = s[c]; }
        blk[g.row[i].base + b] = cad_enc(p);
    }
    h.magic = CAD_MAGIC_F; h.key = CAD_KEY; h.frame = frame; h.headseq = 0; h.level = CAD_FLAT; h.state = 1; h.w = 1920; h.h = 1080; h.game_us = 16683; h.q[0] = h.q[1] = h.q[2] = 0; h.q[3] = 1;
    for (int i = 0; i < 8; i++) h.uv[i] = uv[i];
    h.count = (uint16_t)((g.nblk + CAD_BLKS - 1) / CAD_BLKS); return h.count;
}
X uint32_t t_packet(uint32_t i, uint8_t *o, uint32_t read_us, uint32_t age_us)
{
    uint32_t f = i * CAD_BLKS, k = cad_in(&g, i); h.idx = (uint16_t)i; h.first = f; h.blocks = (uint16_t)k; h.sent = ++sent; h.read_us = read_us; h.age_us = age_us;
    memcpy(o, &h, sizeof h); memcpy(o + sizeof h, blk + f, k * 8); return (uint32_t)sizeof h + k * 8;
}
X uint32_t t_seq(void) { return ++sent; }
