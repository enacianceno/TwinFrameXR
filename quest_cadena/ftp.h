// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// ftp.h: leer un archivo de la PS4 por el FTP de GoldHEN (v1.42). Solo sabe leer: no tiene ordenes de escribir, borrar ni cambiar nada.
// Solo habla con direcciones de la red local, y la conexion de datos va siempre a la misma PS4, diga lo que diga la respuesta.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include "lanzcomun.h"
#ifdef _WIN32
#include <winsock2.h>
#define ft_close closesocket
static void ft_limit(int s, int ms) { DWORD v = (DWORD)ms; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&v, sizeof v); setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char *)&v, sizeof v); }
static bool ft_wait(int, int) { return true; }
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#define ft_close close
static void ft_limit(int s, int ms) { timeval v{ ms / 1000, ms % 1000 * 1000 }; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &v, sizeof v); setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &v, sizeof v); }
#endif
static int ft_open(uint32_t ip, int port)
{
    int s = (int)socket(AF_INET, SOCK_STREAM, 0); if (s < 0) return -1; ft_limit(s, 4000);      // en Android el limite de envio vale tambien para conectar
    sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons((uint16_t)port); a.sin_addr.s_addr = ip; if (connect(s, (sockaddr *)&a, sizeof a)) { ft_close(s); return -1; } return s;
}
struct Ftp {
    int s = -1; uint32_t ip = 0; std::string buf;
    ~Ftp() { if (s >= 0) ft_close(s); }
    int reply(std::string *text = nullptr)                       // numero de la respuesta, o -1
    {
        for (int lines = 0; lines < 200; lines++) {
            size_t e; while ((e = buf.find('\n')) == std::string::npos) { char b[512]; int n = (int)recv(s, b, sizeof b, 0); if (n <= 0 || buf.size() > 16384) return -1; buf.append(b, (size_t)n); }
            std::string l = buf.substr(0, e); buf.erase(0, e + 1); if (l.size() >= 4 && l[0] >= '1' && l[0] <= '5' && l[3] == ' ') { if (text) *text = l; return atoi(l.c_str()); }
        }
        return -1;
    }
    int cmd(const std::string &c, std::string *text = nullptr) { std::string l = c + "\r\n"; return send(s, l.data(), (int)l.size(), 0) == (int)l.size() ? reply(text) : -1; }
    bool start(uint32_t to) { if (!lz_private(to)) return false; ip = to; s = ft_open(ip, 2121); if (s < 0 || reply() != 220) return false; int r = cmd("USER anonymous"); if (r == 331) r = cmd("PASS x"); return r == 230 && cmd("TYPE I") == 200; }
    bool get(const std::string &path, size_t max, std::vector<uint8_t> &o)
    {
        o.clear(); if (path.find_first_of("\r\n") != std::string::npos) return false;
        std::string t; if (cmd("PASV", &t) != 227) return false; int v[6]; size_t p = t.find('('); if (p == std::string::npos || sscanf(t.c_str() + p, "(%d,%d,%d,%d,%d,%d)", v, v + 1, v + 2, v + 3, v + 4, v + 5) != 6 || v[4] < 0 || v[4] > 255 || v[5] < 0 || v[5] > 255) return false;
        int d = ft_open(ip, v[4] * 256 + v[5]); if (d < 0) return false; int r = cmd("RETR " + path); if (r != 150 && r != 125) { ft_close(d); return false; }
        bool ok = true; for (;;) { uint8_t b[16384]; int n = (int)recv(d, (char *)b, sizeof b, 0); if (n < 0) ok = false; if (n <= 0) break; if (o.size() + (size_t)n > max) { ok = false; break; } o.insert(o.end(), b, b + n); }
        ft_close(d); return reply() == 226 && ok;
    }
};
// Una portada de verdad: PNG entero y de tamano razonable.
static bool ft_png(const std::vector<uint8_t> &b)
{
    static const uint8_t h[8] = { 0x89, 'P', 'N', 'G', 13, 10, 26, 10 }; if (b.size() < 57 || memcmp(b.data(), h, 8) || memcmp(b.data() + 12, "IHDR", 4) || memcmp(b.data() + b.size() - 8, "IEND", 4)) return false;
    auto u = [&](size_t i) { return (uint32_t)b[i] << 24 | (uint32_t)b[i + 1] << 16 | (uint32_t)b[i + 2] << 8 | b[i + 3]; }; return u(16) >= 64 && u(16) <= 1024 && u(20) >= 64 && u(20) <= 1024;
}
