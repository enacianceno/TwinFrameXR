// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// iqtrans.h: transporte comprimido y paridad. Lo comparten la PS4 y la app.
// - Solo se usa si la app lo pide (CAD_F_IQ y un perfil distinto de 0). Sin eso, todo va por el camino de siempre, byte a byte.
// - Cada ojo se comprime entero antes de salir. Si no compensa o tarda demasiado, ese ojo va sin comprimir con las mismas cabeceras.
// - Paridad: los paquetes con centro se reparten en ng grupos alternos (i % ng) y cada grupo lleva un paquete XOR al final del ojo.
//   Aguanta una rafaga de hasta ng paquetes seguidos. La de los dos ojos es igual.
#pragma once
#include "iqcod.h"
#include "perfiles.h"
#define CAD_MAGIC_I 0x31495150u            // "PQI1": bloques de un ojo, comprimidos o no
#define CAD_MAGIC_X 0x31585150u            // "PQX1": paridad de un grupo
#define CAD_F_IQ    4096u                  // la app sabe leerlo. Bits 13 y 14: perfil
#define CAD_F_PROF(f) ((f) >> 13 & 3)
#define IQ_PAY   1280u                     // como los de siempre: la red no ve paquetes mayores
#define IQ_MAXEP 224u                      // paquetes por ojo; dos ojos caben en los 448 de cad_nack_pkt
#define IQ_MAXB  512u                      // bloques por paquete: perder uno no deja un hueco enorme
#define IQ_NG    16u
#define IQ_XH    8u                        // delante de la paridad: first, blocks y largo, tambien en XOR
// Cabecera: cad_img_pkt. idx y count: dentro del ojo. state: bit 0 ojo, bit 1 sin comprimir. game_us: 24 bits, y arriba ng. Detras de los datos, 4 bytes de suma de los bloques ORIGINALES.
enum { IQ_EYE = 1, IQ_RAWP = 2 };
static inline uint32_t iq_sum(const uint64_t *b, uint32_t n) { uint64_t h = 0x9E3779B97F4A7C15ull; for (uint32_t i = 0; i < n; i++) { h = (h ^ b[i]) * 0xD6E8FEB86659FD93ull; h ^= h >> 32; } return (uint32_t)(h ^ h >> 29); }
static uint32_t iq_base(const cad_geo *g, uint32_t e) { return e ? g->half : 0; }
static uint32_t iq_end(const cad_geo *g, uint32_t e) { return e ? g->nblk : g->nl; }
static inline void iq_xor(uint8_t *d, const uint8_t *s, uint32_t n) { uint32_t i = 0; for (; i + 8 <= n; i += 8) { uint64_t a, b; __builtin_memcpy(&a, d + i, 8); __builtin_memcpy(&b, s + i, 8); a ^= b; __builtin_memcpy(d + i, &a, 8); } for (; i < n; i++) d[i] ^= s[i]; }
static inline void iq_xh(uint8_t *h, uint32_t first, uint32_t blocks, uint32_t len) { uint16_t a = (uint16_t)blocks, b = (uint16_t)len; __builtin_memcpy(h, &first, 4); __builtin_memcpy(h + 4, &a, 2); __builtin_memcpy(h + 6, &b, 2); }
