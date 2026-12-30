// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// portadas.h: el hilo que trae de la PS4 la lista de juegos con VR y sus portadas (v1.42). Solo lee, y solo mientras no se juega.
// Las portadas son las que ya tiene la PS4 de quien juega: se guardan en la carpeta privada de la app. En la app no viene ninguna.
#pragma once
#include "ftp.h"
#include "lanza.h"
struct Covers {                             // lo que trae el hilo de las portadas; con su propio cerrojo
    pthread_mutex_t mx = PTHREAD_MUTEX_INITIALIZER; std::vector<uint8_t> png[LZ_N]; uint32_t mask = 0, fresh = 0; std::atomic<uint32_t> ip{0}; std::atomic<bool> want{false}; char dir[400] = "";
};
static Covers g_cv;
static bool cv_read(const char *n, std::vector<uint8_t> &o) { char p[512]; snprintf(p, sizeof p, "%s/%s", g_cv.dir, n); FILE *f = fopen(p, "rb"); if (!f) return false; o.clear(); uint8_t b[4096]; size_t k; while ((k = fread(b, 1, sizeof b, f)) > 0 && o.size() < 4u << 20) o.insert(o.end(), b, b + k); fclose(f); return true; }
static void cv_write(const char *n, const void *d, size_t k) { char p[512], q[520]; snprintf(p, sizeof p, "%s/%s", g_cv.dir, n); snprintf(q, sizeof q, "%s.tmp", p); FILE *f = fopen(q, "wb"); if (!f) return; const bool ok = fwrite(d, 1, k, f) == k; if (fclose(f) || !ok) unlink(q); else rename(q, p); }
static std::string cv_name(int i) { return std::string("portada_") + lz_games[i].title + ".png"; }
static void cv_put(int i, std::vector<uint8_t> &b) { pthread_mutex_lock(&g_cv.mx); g_cv.png[i].swap(b); g_cv.fresh |= 1u << i; pthread_mutex_unlock(&g_cv.mx); }
static void *cv_loop(void *)
{
    std::vector<uint8_t> b; uint32_t have = 0, old = 0; if (cv_read("juegos.txt", b)) old = (uint32_t)atoi(std::string(b.begin(), b.end()).c_str()) & ((1u << LZ_N) - 1);
    for (int i = 0; i < LZ_N; i++) if (old >> i & 1 && cv_read(cv_name(i).c_str(), b) && ft_png(b)) { cv_put(i, b); have |= 1u << i; }
    pthread_mutex_lock(&g_cv.mx); g_cv.mask = old; pthread_mutex_unlock(&g_cv.mx); LOG("portadas guardadas: juegos %x, imagenes %x", old, have);
    for (int wait = 0; g_run; ) {                                // mientras se juega no se pide nada: want esta apagado
        usleep(200000); if (wait > 0) { wait--; continue; } const uint32_t ip = g_cv.ip; if (!g_cv.want || !ip) continue;
        Ftp f; if (!f.start(ip) || !f.get("/data/GoldHEN/plugins.ini", 65536, b)) { wait = 75; LOG("portadas: la PS4 no deja leer la lista"); continue; }
        const uint32_t m = lz_active(std::string(b.begin(), b.end())); bool all = true;
        for (int i = 0; i < LZ_N && g_cv.want; i++) if (m >> i & 1 && !(have >> i & 1)) { if (f.get(std::string("/user/appmeta/") + lz_games[i].title + "/icon0.png", 4u << 20, b) && ft_png(b)) { cv_write(cv_name(i).c_str(), b.data(), b.size()); cv_put(i, b); have |= 1u << i; } else { all = false; break; } }
        if (m != old) { char s[16]; const int k = snprintf(s, sizeof s, "%u", m); cv_write("juegos.txt", s, (size_t)k); LOG("juegos con VR lista: %x", m); } old = m;
        pthread_mutex_lock(&g_cv.mx); g_cv.mask = m; pthread_mutex_unlock(&g_cv.mx); wait = all ? 300 : 50;      // al minuto se vuelve a mirar, por si hay un juego nuevo
    }
    return nullptr;
}
