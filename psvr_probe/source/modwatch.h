// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// modwatch.h: logica de vigilancia de modulos de psvr_probe v1.12 y v1.13.
// No llama a la consola directamente: todo pasa por mw_api, para poder probarla
// en el PC con datos simulados. No usa libc.
//
// Reglas:
//  - Un fallo de consulta se escribe como ERROR, nunca como "no cargado".
//  - "no visto" solo se afirma si libkernel era visible y no hubo errores.
//  - Un modulo solo se da por descargado si la consulta que lo mostraba
//    funciono en esta revision y ya no lo incluye.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef struct {
    int32_t (*list_pub)(int32_t *h, size_t max, size_t *n);
    int32_t (*info_pub)(int32_t h, void *info);
    int32_t (*list_int)(int32_t *h, size_t max, size_t *n); // NULL si no existe
    int32_t (*info_int)(int32_t h, void *info);             // NULL si no existe
    uint64_t (*now_us)(void);
    void (*emit)(const char *text, size_t len);             // escribe y sincroniza
} mw_api;

#define MW_MAX        512
#define MW_NAME       96
#define MW_INFO_PUB   0x160 // OrbisKernelModuleInfo (cabecera de OpenOrbis)
#define MW_INFO_INT   0x1A8 // estructura ampliada; si el tamano no vale, dara error
#define MW_SCAN_MAX   0x200
#define MW_GAP_US     2000000u
enum { MW_PUB = 1, MW_INT = 2, MW_SCAN = 4 };

typedef struct {
    int32_t  handle;
    int32_t  err;            // ultimo error al pedir el nombre (0 = ninguno)
    char     name[MW_NAME];  // "" = nombre desconocido
    uint8_t  src;            // consultas que lo han mostrado
    uint8_t  now;            // consultas que lo muestran en esta revision
    bool     present;
} mw_mod;

typedef struct { const char *name; uint64_t first_us; int32_t handle; bool seen; } mw_target;

static mw_api    mw;
static mw_mod    mw_mods[MW_MAX];
static size_t    mw_count;
static int32_t   mw_handles[MW_MAX];
static uint64_t  mw_info[512];       // 4 KB: margen de sobra sobre MW_INFO_INT
static char      mw_buf[16384];
static size_t    mw_len;
static uint32_t  mw_polls, mw_clean, mw_changes;
static uint64_t  mw_last_us;
static int32_t   mw_last_pub, mw_last_int;
static int       mw_valid = -1;      // -1 aun sin decidir
static bool      mw_full_warned;
static mw_target mw_targets[] = {
    { "libSceHmd", 0, 0, false }, { "libSceVrTracker", 0, 0, false },
    { "libSceHmdSetupDialog", 0, 0, false }, { "libSceCamera", 0, 0, false },
    { "libSceMove", 0, 0, false },
};
#define MW_NTARGETS (sizeof(mw_targets) / sizeof(mw_targets[0]))

// --- texto ---------------------------------------------------------------
static void mw_flush(void) { if (mw_len) { mw.emit(mw_buf, mw_len); mw_len = 0; } }
static void mw_c(char c) { if (mw_len == sizeof(mw_buf)) mw_flush(); mw_buf[mw_len++] = c; }
static void mw_s(const char *s) { while (*s) mw_c(*s++); }
static void mw_u(uint64_t v)
{
    char t[20]; int n = 0;
    do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n) mw_c(t[--n]);
}
static void mw_x(uint32_t v)
{
    mw_s("0x");
    for (int sh = 28; sh >= 0; sh -= 4) mw_c("0123456789abcdef"[(v >> sh) & 0xf]);
}
static void mw_t(uint64_t us)   // segundos.milesimas
{
    uint32_t ms = (uint32_t)((us / 1000) % 1000);
    mw_u(us / 1000000); mw_c('.');
    mw_c((char)('0' + ms / 100)); mw_c((char)('0' + ms / 10 % 10)); mw_c((char)('0' + ms % 10));
}
static void mw_line(uint64_t t) { mw_c('['); mw_t(t); mw_s("] "); }

// --- nombres ---------------------------------------------------------------
static bool mw_eq(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static bool mw_base_eq(const char *file, const char *base)  // ignora la extension
{
    while (*base && *file == *base) { file++; base++; }
    return !*base && (*file == 0 || *file == '.');
}
static bool mw_is_libkernel(const char *n)
{
    const char *p = "libkernel";
    while (*p && *n == *p) { n++; p++; }
    return !*p;
}

#define MW_BAD_NAME ((int32_t)0xffff0001) // la consulta fue bien, pero el nombre no es legible

static int32_t mw_query(int32_t (*fn)(int32_t, void *), size_t size, int32_t h, char *out)
{
    volatile uint64_t *w = mw_info;
    for (size_t i = 0; i < sizeof(mw_info) / 8; i++) w[i] = 0;
    w[0] = size;
    int32_t r = fn(h, mw_info);
    if (r < 0) return r;
    const char *n = (const char *)mw_info + 8;
    size_t i = 0;
    for (; i < MW_NAME - 1 && n[i]; i++) {
        if (n[i] < 0x20 || n[i] > 0x7e) return MW_BAD_NAME;
        out[i] = n[i];
    }
    out[i] = 0;
    return i ? 0 : MW_BAD_NAME;
}

// 0 = nombre obtenido; si no, el error de la ultima consulta disponible.
static int32_t mw_get_name(int32_t h, char *out)
{
    int32_t r = mw_query(mw.info_pub, MW_INFO_PUB, h, out);
    if (r != 0 && mw.info_int) r = mw_query(mw.info_int, MW_INFO_INT, h, out);
    return r;
}

// --- revision ----------------------------------------------------------------
static void mw_add(uint64_t t, int32_t h, uint8_t src)
{
    for (size_t i = 0; i < mw_count; i++)
        if (mw_mods[i].present && mw_mods[i].handle == h) { mw_mods[i].now |= src; mw_mods[i].src |= src; return; }
    size_t k = 0;
    while (k < mw_count && mw_mods[k].present) k++;   // reutiliza huecos
    if (k == MW_MAX) {
        if (!mw_full_warned) { mw_line(t); mw_s("ERROR tabla de modulos llena\n"); mw_full_warned = true; }
        return;
    }
    if (k == mw_count) mw_count++;
    mw_mod *m = &mw_mods[k];
    m->handle = h; m->err = 0; m->name[0] = 0; m->src = m->now = src; m->present = true;
}

// Devuelve true si la lista se obtuvo completa.
static bool mw_list(uint64_t t, int32_t (*fn)(int32_t *, size_t, size_t *), uint8_t src,
                    const char *label, int32_t *last)
{
    size_t n = 0;
    int32_t r = fn(mw_handles, MW_MAX, &n);
    if (r >= 0 && n > MW_MAX) { n = MW_MAX; r = -2; }
    if (r >= 0) r = 0;
    if (r != *last) {
        mw_line(t);
        if (r == 0) { mw_s("RECUPERADA consulta "); mw_s(label); mw_c('\n'); }
        else { mw_s("ERROR consulta "); mw_s(label); mw_s(" -> "); mw_x((uint32_t)r);
               mw_s(r == -2 ? " (lista truncada)\n" : "\n"); }
        *last = r;
    }
    if (r == 0 || r == -2) for (size_t i = 0; i < n; i++) mw_add(t, mw_handles[i], src);
    return r == 0;
}

static void mw_note_target(uint64_t t, const mw_mod *m)
{
    for (size_t i = 0; i < MW_NTARGETS; i++)
        if (!mw_targets[i].seen && mw_base_eq(m->name, mw_targets[i].name)) {
            mw_targets[i].seen = true; mw_targets[i].first_us = t; mw_targets[i].handle = m->handle;
        }
}

static void mw_mod_line(uint64_t t, const char *what, const mw_mod *m)
{
    mw_line(t); mw_s(what); mw_s(" handle="); mw_x((uint32_t)m->handle); mw_c(' ');
    mw_s(m->name[0] ? m->name : "(nombre desconocido)");
}

static void mw_poll(void)
{
    uint64_t t = mw.now_us();
    char name[MW_NAME];
    uint8_t ok = 0;
    bool errors = false;

    if (mw_polls && t - mw_last_us > MW_GAP_US) {
        mw_line(t); mw_s("AVISO hueco sin revisar de "); mw_t(t - mw_last_us); mw_s(" s\n");
    }
    mw_last_us = t;
    mw_polls++;
    mw_full_warned = false;
    for (size_t i = 0; i < mw_count; i++) mw_mods[i].now = 0;

    if (mw_list(t, mw.list_pub, MW_PUB, "lista publica", &mw_last_pub)) ok |= MW_PUB; else errors = true;
    if (mw.list_int) {
        if (mw_list(t, mw.list_int, MW_INT, "lista interna", &mw_last_int)) ok |= MW_INT; else errors = true;
    }
    if (!(ok & MW_INT)) {   // sin lista interna: probar los numeros de modulo uno a uno
        bool any = false;
        for (int32_t h = 0; h < MW_SCAN_MAX; h++)
            if (mw_get_name(h, name) == 0) { mw_add(t, h, MW_SCAN); any = true; }
        if (any) ok |= MW_SCAN;
    }
    if (mw_full_warned) errors = true;

    bool kernel = false;
    for (size_t i = 0; i < mw_count; i++) {
        mw_mod *m = &mw_mods[i];
        if (!m->present) continue;
        if (!m->now) {
            if (m->src & ok) {
                mw_mod_line(t, "- DESCARGADO", m); mw_c('\n');
                m->present = false; mw_changes++;
            }
            continue;   // si su consulta fallo, se conserva: no se sabe
        }
        bool fresh = !m->name[0] && !m->err;
        int32_t r = mw_get_name(m->handle, name);
        if (r != 0) {
            errors = true;
            if (r != m->err) {
                mw_mod_line(t, "ERROR al pedir el nombre", m); mw_s(" -> "); mw_x((uint32_t)r);
                mw_s(r == MW_BAD_NAME ? " (nombre ilegible)\n" : "\n");
                m->err = r; mw_changes++;
            }
        } else {
            m->err = 0;
            if (!mw_eq(m->name, name)) {
                bool replaced = m->name[0] != 0;
                size_t k = 0;
                do m->name[k] = name[k]; while (name[k++]);
                mw_mod_line(t, replaced ? "* REEMPLAZADO por" : (fresh ? "+ CARGADO" : "+ IDENTIFICADO"), m);
                mw_s(" visto_por="); if (m->now & MW_PUB) mw_c('P'); if (m->now & MW_INT) mw_c('I'); if (m->now & MW_SCAN) mw_c('B');
                mw_c('\n');
                mw_changes++;
            }
            mw_note_target(t, m);
        }
        if (mw_is_libkernel(m->name)) kernel = true;
    }

    if ((int)kernel != mw_valid) {
        mw_line(t);
        mw_s(kernel ? "METODO VALIDO: libkernel es visible\n"
                    : "METODO NO VALIDO: libkernel no es visible; la ausencia de una libreria no significa nada\n");
        mw_valid = kernel;
    }
    if (kernel && !errors) mw_clean++;
    mw_flush();
}

static void mw_summary(const char *title)
{
    uint64_t t = mw.now_us();
    size_t present = 0, unknown = 0;
    for (size_t i = 0; i < mw_count; i++)
        if (mw_mods[i].present) { present++; if (!mw_mods[i].name[0]) unknown++; }
    mw_line(t); mw_s(title);
    mw_s(": revisiones="); mw_u(mw_polls); mw_s(" validas_sin_errores="); mw_u(mw_clean);
    mw_s(" cambios="); mw_u(mw_changes); mw_s(" modulos="); mw_u(present);
    mw_s(" sin_nombre="); mw_u(unknown); mw_c('\n');
    for (size_t i = 0; i < MW_NTARGETS; i++) {
        const mw_target *g = &mw_targets[i];
        mw_s("    "); mw_s(g->name); mw_s(": ");
        if (g->seen) { mw_s("VISTO por primera vez en "); mw_t(g->first_us); mw_s(" s, handle="); mw_x((uint32_t)g->handle); }
        else if (mw_clean == 0) mw_s("DESCONOCIDO (ninguna revision valida)");
        else if (mw_clean == mw_polls) { mw_s("no visto en "); mw_u(mw_clean); mw_s(" revisiones validas"); }
        else { mw_s("NO CONCLUYENTE: no visto, pero "); mw_u(mw_polls - mw_clean); mw_s(" revisiones con errores o no validas"); }
        mw_c('\n');
    }
    mw_flush();
}
// --- consultas rapidas (v1.13) -------------------------------------------------
// Handle de un modulo cargado, o -1.
static int32_t mw_find(const char *base)
{
    for (size_t i = 0; i < mw_count; i++)
        if (mw_mods[i].present && mw_base_eq(mw_mods[i].name, base)) return mw_mods[i].handle;
    return -1;
}

// true si la lista interna contiene algun modulo aun no conocido. No escribe nada.
static bool mw_has_new(void)
{
    size_t n = 0;
    if (!mw.list_int || mw.list_int(mw_handles, MW_MAX, &n) < 0) return false;
    if (n > MW_MAX) n = MW_MAX;
    for (size_t i = 0; i < n; i++) {
        size_t k = 0;
        while (k < mw_count && !(mw_mods[k].present && mw_mods[k].handle == mw_handles[i])) k++;
        if (k == mw_count) return true;
    }
    return false;
}
