// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// lanzcomun.h: lo que comparten la app de la Quest y el lanzador de la PS4. C puro, sin llamadas al sistema.
// El lanzador sabe abrir uno de los juegos de lz_games y, desde la v0.4, cerrar el que este abierto si es de esa lista. La app lo pregunta siempre antes. No lee ni escribe archivos y no obedece ninguna otra orden.
// LZ_WAKE no es para el lanzador: va al plugin del juego (puerto del juego), que cierra el lanzador en pausa y lo abre de nuevo. Solo si la VR ya acabo.
// La clave evita paquetes ajenos por error; no es seguridad: solo red local, como el resto del proyecto.
#ifndef LZ_COMUN_H
#define LZ_COMUN_H
#include <stdint.h>
#include <stdbool.h>
#define LZ_PORT 9778
#define LZ_KEY  0x5133535051334c31ull
#define LZ_VER  3                          // 3: "cerrado" es de fiar (v0.5); el 2 podia decirlo sin haber cerrado nada
#define LZ_MAGIC_Q 0x314c5150u             // "PQL1" Quest -> PS4
#define LZ_MAGIC_R 0x324c5150u             // "PQL2" PS4 -> Quest
enum { LZ_ASK = 0, LZ_LAUNCH = 1, LZ_CLOSE = 2, LZ_WAKE = 3 };
#define CAD_S_WAKE 4u                      // en rsv del estado del plugin: sabe despertar el lanzador
#define CAD_S_GAME(i) ((uint32_t)((i) + 1) << 8)      // ... y que juego es, por su sitio en lz_games (v1.46). 0: no lo dice
enum { LZ_READY, LZ_OPENING, LZ_OPENED, LZ_BUSY, LZ_REFUSED, LZ_UNKNOWN, LZ_CLOSING, LZ_CLOSED };      // esperando; abriendo; abierto (o ya lo estaba); hay otro juego abierto; la PS4 no quiso (code); no es un juego de la lista; cerrando; ya no hay juego abierto
typedef struct { uint32_t magic, seq; uint64_t key; uint32_t cmd, id; char title[12]; uint32_t rsv; } lz_ask_pkt;                       // 40 bytes. id: uno distinto por cada pulsacion, para que los repetidos no abran nada dos veces
typedef struct { uint32_t magic, seq; uint64_t key; uint16_t ver, state; uint32_t id; int32_t code; uint32_t big; char title[12]; uint32_t rsv; } lz_rep_pkt;      // 48 bytes. big: hay un juego abierto; title: cual, si se sabe
typedef char lz_sz1[sizeof(lz_ask_pkt) == 40 && sizeof(lz_rep_pkt) == 48 ? 1 : -1];
#define LZ_N 4
static const struct { const char *title, *name; } lz_games[LZ_N] = {
    { "CUSA15089", "STAR WARS: Squadrons" }, { "CUSA07202", "Ace Combat 7" }, { "CUSA04508", "Farpoint" }, { "CUSA04841", "No Man's Sky" } };
static int lz_find(const char *t)           // t: 12 letras, con ceros detras
{ for (int i = 0; i < LZ_N; i++) { int k = 0; while (k < 9 && t[k] == lz_games[i].title[k]) k++; if (k == 9 && !t[9] && !t[10] && !t[11]) return i; } return -1; }
static bool lz_private(uint32_t ip) { uint32_t a = ip & 255, b = ip >> 8 & 255; return a == 10 || a == 127 || (a == 192 && b == 168) || (a == 172 && b >= 16 && b < 32); }      // como va en la red
#endif
