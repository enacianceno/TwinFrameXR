// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// psvr_probe v1.37. Con PARTIDA: partida por WiFi (cadena.h), solo para los juegos de perfil.h y con seguro de arranque (seguro.h). Sin ella: T2o, cola de computo propia y compresor ETC2 sobre memoria propia (gpujob.h).
// 24 tramos de 2 s con y sin carga; ninguna imagen del juego copiada, ninguna etiqueta retenida.
//
// Diferencias con la v1.19 (vrmode.h):
//  - El modo de video VR y el inicio de la reproyeccion nunca llegan a la consola.
//  - De cada imagen de ojo: direccion, tamano, formato, organizacion y una muestra de 8 KB (solo lectura).
//  - Se ponen a cero las etiquetas de los fotogramas sustituidos, como hace la reproyeccion real.
//  - Esos ganchos y el hilo siguen mientras el juego este en VR.
// Diferencias con la v1.18:
//  - sceHmdGetFieldOfView y sceHmdGet2DEyeOffset dan exito durante la ficcion, solo para el
//    identificador vigente. No se finge nada que cambie el modo de video o reciba imagenes.
//  - Si el juego reabre el visor mas de 20 veces, se deja de fingir y se guarda lo ultimo que fallo.
//  - Criterio corregido: exito solo con seguimiento, modo de video o reproyeccion.
//  - 25 funciones que solo se contaban se anotan ahora con su respuesta real.
//  - Al arrancar mira, sin tocar nada, que funciones de seguimiento importa el juego.
//  - El intento usado se anota en spoof_usado_v125.txt; los anteriores no se tocan.
//
// Firmas y valores de la interfaz: ver THIRD_PARTY.md.

#include <sched.h>   // antes que las cabeceras de Orbis: define sched_param
#include <Common.h>
#include <orbis/libkernel.h>
#include "fakeplan.h"

#define PLUGIN_NAME "psvr_probe"
#ifdef FARPOINT
#define PLUGIN_VER  "fp-0.14"
#define VER_TAG     "fp_08"
#elif defined AC7
#define PLUGIN_VER  "ac7-0.14"
#define VER_TAG     "ac7_10"
#elif defined PARTIDA
#define PLUGIN_VER  "1.46"
#define VER_TAG     "v146"
#elif defined CADENA
#define PLUGIN_VER  "1.26"
#define VER_TAG     "v126"
#else
#define PLUGIN_VER  "1.32"
#define VER_TAG     "v132g"     // T2o: su intento y su archivo no se mezclan con los de la partida
#endif
#ifdef FARPOINT
#define DATA_DIR    "/data/psvrquest/farpoint"
#elif defined AC7
#define DATA_DIR    "/data/psvrquest/ac7"      // su configuracion, su marca y sus registros: nada compartido con Squadrons
#else
#define DATA_DIR    "/data/psvrquest"
#endif
#define OUT_PATH    DATA_DIR "/hmd.txt"
#define OUT_PREV    DATA_DIR "/hmd_prev.txt"
#define CFG_PATH    DATA_DIR "/config.txt"
#define MARK_PATH   DATA_DIR "/arranque.txt"     // seguro.h
#define USED_PATH   DATA_DIR "/spoof_usado_" VER_TAG ".txt"

#ifdef PARTIDA
#define WATCH_US     (1ull << 62) // sin final: hasta cerrar el juego
#elif defined CADENA
#define WATCH_US     900000000ull // 15 minutos
#else
#define WATCH_US     300000000ull // 5 minutos
#endif
#define FAST_US      2000u        // hasta que aparece libSceHmd
#define SLOW_US      50000u
#define FAKE_US      5000u        // mientras se finge: vaciar la cola a menudo
#define FAST_LIMIT   60000000ull  // la espera rapida dura 1 minuto como mucho
#define POLL_US      500000ull
#define SUMMARY_US   30000000ull
#define PRIO_LOWEST  767          // rango de la PS4: 256 (alta) a 767 (baja)

#define K_O_WRONLY 0x0001
#define K_O_APPEND 0x0008
#define K_O_CREAT  0x0200
#define K_O_TRUNC  0x0400
#define K_O_EXCL   0x0800

#define attr_public        __attribute__((visibility("default")))
#define attr_module_hidden __attribute__((weak)) __attribute__((visibility("hidden")))
// GoldHEN llama a plugin_load con la pila desalineada (medido en T1 y T2).
#define attr_entry         __attribute__((force_align_arg_pointer, noinline))

attr_public const char *g_pluginName = PLUGIN_NAME;
attr_public const char *g_pluginDesc = "Anota llamadas a libSceHmd; con spoof=1 finge un visor, su ventana, sus datos y una camara y una cabeza cerca de 1 minuto, mide el ritmo y prueba una carga pequena propia en la GPU.";
attr_public const char *g_pluginAuth = "psvrquest";
attr_public uint32_t g_pluginVersion = 
#ifdef PARTIDA
    0x00001370; // 1.37
#elif defined CADENA
    0x00001260; // 1.26
#else
    0x00001320; // 1.32
#endif

_Static_assert(sizeof(OrbisKernelModuleInfo) == MW_INFO_PUB, "OrbisKernelModuleInfo");
_Static_assert(sizeof(OrbisKernelModule) == sizeof(int32_t), "OrbisKernelModule");

static int32_t g_fd = -1;
#define OUT_MAX (64ull << 20)
static volatile bool g_stop;
static bool g_threadOk;
static OrbisPthread g_thread;
static OrbisNotificationRequest g_req;

// El archivo queda abierto: cada bloque se escribe y sincroniza en el momento.
static void out_emit(const char *text, size_t len)
{
    if (g_fd < 0) return;
    static uint64_t total; if (total > OUT_MAX) return;                // seguro para el disco: a unos 10 MB cada 12 horas no se llega
    total += len; if (total > OUT_MAX) { text = "REGISTRO LLENO: no se escribe mas\n"; len = 34; }
    while (len) {
        int64_t w = (int64_t)sceKernelWrite(g_fd, text, len);
        if (w <= 0) break;
        text += w; len -= (size_t)w;
    }
    sceKernelFsync(g_fd);
}

static void say(const char *s) { mw_line(mw.now_us()); mw_s(s); mw_c('\n'); mw_flush(); }

static bool g_plain;      // acentos=0 en config.txt
static void notify(const char *text)
{
    memset(&g_req, 0, sizeof(g_req));
    g_req.type = NotificationRequest;
    g_req.useIconImageUri = 1;
    g_req.targetId = -1;
    tx_copy(g_req.message, sizeof(g_req.message), text, g_plain);
    strncpy(g_req.iconUri, "cxml://psnotification/tex_icon_system", sizeof(g_req.iconUri) - 1);
    sceKernelSendNotificationRequest(0, &g_req, sizeof(g_req), 0);
}

static int32_t list_pub(int32_t *h, size_t max, size_t *n) { return sceKernelGetModuleList((OrbisKernelModule *)h, max, n); }
static int32_t info_pub(int32_t h, void *info) { return sceKernelGetModuleInfo(h, (OrbisKernelModuleInfo *)info); }

// Busca un simbolo de libkernel. El numero de modulo de libkernel no esta
// documentado: se prueban los habituales y luego un rango corto. sceKernelDlsym
// solo consulta; no carga nada.
static void *find_symbol(const char *name)
{
    static const int32_t first[] = { 0x2001, 0x1, 0x2 };
    void *p = NULL;
    int32_t r0 = 0, h = -1;
    for (int32_t i = 0; i < 3 + 0x100; i++) {
        int32_t k = i < 3 ? first[i] : (i - 3 < 0x80 ? i - 3 : 0x2000 + (i - 3 - 0x80));
        p = NULL;
        int32_t r = sceKernelDlsym(k, name, &p);
        if (i == 0) r0 = r;
        if (r >= 0 && p) { h = k; break; }
        p = NULL;
    }
    mw_line(mw.now_us()); mw_s(name);
    if (p) { mw_s(": encontrada, handle="); mw_x((uint32_t)h); mw_c('\n'); }
    else { mw_s(": ERROR, no encontrada (0x2001 -> "); mw_x((uint32_t)r0); mw_s(")\n"); }
    mw_flush();
    return p;
}

static void resolve_internal(void)
{
    mw.list_int = (int32_t (*)(int32_t *, size_t, size_t *))find_symbol("sceKernelGetModuleListInternal");
    mw.info_int = (int32_t (*)(int32_t, void *))find_symbol("sceKernelGetModuleInfoInternal");
}

// --- acceso de hookslots.h a la consola ------------------------------------
static void *hs_symbol(int32_t module, const char *name, int32_t *err)
{
    void *p = NULL;
    int32_t r = sceKernelDlsym(module, name, &p);
    if (r < 0) { *err = r; return NULL; }
    return p;
}

static bool hs_range(uint64_t p, uint64_t *start, uint64_t *end, int32_t *prot)
{
    void *s = NULL, *e = NULL;
    if (sceKernelQueryMemoryProtection((void *)p, &s, &e, prot) < 0) return false;
    *start = (uint64_t)s; *end = (uint64_t)e;
    return true;
}

static int32_t hs_protect(uint64_t page, size_t size, int32_t prot) { return sceKernelMprotect((void *)page, size, prot); }

#ifdef AC7
static uint64_t hs_self(void) { return (uint64_t)scePthreadSelf(); }
static void hs_tname(char *o) { char b[64]; b[0] = 0; if (scePthreadGetname(scePthreadSelf(), b) < 0) b[0] = 0; for (int i = 0; i < 23; i++) { o[i] = b[i]; if (!b[i]) break; } o[23] = 0; }
#endif
static int32_t hs_wake(uint64_t eq, int32_t id) { return sceKernelTriggerUserEvent((OrbisKernelEqueue)eq, id, NULL); }
// Imagen de camara vacia: memoria flexible a cero, legible por la GPU. Solo se pide si el juego inicia la camara y
// si sobran 16 MB: la del juego no se toca. No se devuelve hasta cerrar el juego.
static uint64_t hs_gpu_mem(uint32_t n)
{
    size_t size = (n + 0x3fffu) & ~(size_t)0x3fff, avail = 0; void *p = NULL;
    int32_t r = ((int32_t (*)(size_t *))(void *)sceKernelAvailableFlexibleMemorySize)(&avail);
    if (r < 0 || avail < size + (16u << 20)) return 0;
    r = sceKernelMapNamedFlexibleMemory(&p, size, 0x33, 0, "psvr_probe");   // CPU y GPU, leer y escribir
    if (r < 0 || !p) return 0;
    memset(p, 0, size);
    return (uint64_t)p;
}
// Memoria para los sucesos de la medida, solo de la CPU. Primero flexible, si quedan 8 MB libres despues; si no, directa,
// solo si el mayor hueco deja 64 MB. No se devuelve hasta cerrar el juego.
static bool md_memory(void)
{
    size_t avail = 0, size = 0; void *p = NULL; off_t at = 0;
    int32_t r = ((int32_t (*)(size_t *))(void *)sceKernelAvailableFlexibleMemorySize)(&avail);
    mw_line(mw.now_us()); mw_s("memoria para la medida: flexible libre KB="); mw_u(r < 0 ? 0 : avail >> 10);
    if (r >= 0 && avail >= MD_BYTES + (8u << 20)) {
        r = sceKernelMapNamedFlexibleMemory(&p, MD_BYTES, 0x03, 0, "psvr_probe_med");
        if (r < 0) p = NULL;
    }
    if (!p) {
        r = ((int32_t (*)(off_t, off_t, size_t, off_t *, size_t *))(void *)sceKernelAvailableDirectMemorySize)(0, (off_t)sceKernelGetDirectMemorySize(), 0x10000, &at, &size);
        mw_s(" directa libre KB="); mw_u(r < 0 ? 0 : size >> 10);
        if (r >= 0 && size >= MD_BYTES + (64u << 20)) {
            r = ((int32_t (*)(size_t, size_t, int32_t, off_t *))(void *)sceKernelAllocateMainDirectMemory)(MD_BYTES, 0x10000, 0, &at);
            if (r >= 0) {
                r = sceKernelMapDirectMemory(&p, MD_BYTES, 0x03, 0, at, 0x10000);
                if (r < 0) { p = NULL; sceKernelReleaseDirectMemory(at, MD_BYTES); }
            }
        }
        if (p) mw_s(" (se usa directa)");
    }
    mw_s(p ? " -> reservada\n" : " -> NO HAY\n"); mw_flush();
    if (!p) return false;
    memset(p, 0, MD_BYTES);
#ifdef PARTIDA
    if (!gl_mem) {                     // niveles 6 a 8; sin ella se sigue con el procesador
        uint64_t g = hs_gpu_mem(GL_MEM); mw_line(mw.now_us()); mw_s("memoria para la GPU: KB="); mw_u(GL_MEM >> 10); mw_s(g && !(g & 0x3fff) ? " -> reservada\n" : " -> NO HAY\n"); mw_flush();
        if (g && !(g & 0x3fff)) { gl_mem = g; gl_prepare(); }
    }
#endif
#ifndef CADENA
    if (!gj_mem) {                     // la carga: memoria propia de CPU y GPU; sin ella la prueba no tiene sentido
        uint64_t g = hs_gpu_mem(GJ_MEM);
        mw_line(mw.now_us()); mw_s("memoria para la carga: KB="); mw_u(GJ_MEM >> 10); mw_s(g && !(g & 0x3fff) ? " -> reservada\n" : " -> NO HAY\n"); mw_flush();
        if (!g || (g & 0x3fff)) return false;
        gj_mem = g; gj_prepare();
    }
#endif
    md_buf = (uint64_t)p;
    return true;
}
// Nunca se sobrescribe uno que ya exista.
static int32_t md_open_file(uint32_t n)
{
    (void)n;
#ifdef PARTIDA
    sceKernelRename(DATA_DIR "/medida_" VER_TAG ".bin", DATA_DIR "/medida_" VER_TAG "_anterior.bin");      // se guardan las dos ultimas
#endif
    return sceKernelOpen(DATA_DIR "/medida_" VER_TAG ".bin", K_O_WRONLY | K_O_CREAT | K_O_EXCL, 0777);
}
static int32_t md_write_file(int32_t fd, const void *b, uint32_t n)
{
    const char *q = (const char *)b;
    while (n) { int64_t w = (int64_t)sceKernelWrite(fd, q, n); if (w <= 0) return w < 0 ? (int32_t)w : -1; q += w; n -= (uint32_t)w; }
    return 0;
}
static int32_t md_close_file(int32_t fd) { int32_t r = sceKernelFsync(fd), c = sceKernelClose(fd); return r < 0 ? r : c; }
static uint64_t unix_us(void) { OrbisKernelTimeval v; memset(&v, 0, sizeof v); return sceKernelGettimeofday(&v) < 0 ? 0 : (uint64_t)v.tv_sec * 1000000 + (uint64_t)v.tv_usec; }
static void sleep_us(uint32_t us) { sceKernelUsleep(us); }

// Segmentos de datos de eboot.bin: unico sitio donde se buscan punteros.
static uint64_t g_seg[4][2];
static size_t g_nseg;
static uint32_t g_kb[4], g_nkb;      // tamano de cada parte del programa: identifica la version (perfil.h)

static void read_eboot_segments(void)
{
    static OrbisKernelModuleInfo mi;
    int32_t h = mw_find("eboot");
    memset(&mi, 0, sizeof(mi));
    mi.size = sizeof(mi);
    int32_t r = h < 0 ? -1 : sceKernelGetModuleInfo(h, &mi);
    if (r < 0) { mw_line(mw.now_us()); mw_s("ERROR segmentos de eboot.bin -> "); mw_x((uint32_t)r); mw_c('\n'); mw_flush(); return; }
    for (uint32_t i = 0; i < mi.segmentCount && i < 4; i++) {
        const OrbisKernelModuleSegmentInfo *g = &mi.segmentInfo[i];
        mw_line(mw.now_us()); mw_s("eboot.bin segmento "); mw_u(i); mw_s(": KB="); mw_u(g->size >> 10); g_kb[g_nkb++] = (uint32_t)(g->size >> 10);
        mw_s(" prot="); mw_x((uint32_t)g->prot);
        if (!g->address || !g->size || (g->prot & HS_X)) { mw_s(" (no se busca)\n"); continue; }
        mw_s(" (se busca)\n");
        g_seg[g_nseg][0] = (uint64_t)g->address;
        g_seg[g_nseg][1] = (uint64_t)g->address + g->size;
        g_nseg++;
    }
    if (mi.segmentCount) hs_code_base = (uint64_t)mi.segmentInfo[0].address;
    mw_flush();
}

// true solo si una linea de config.txt empieza por "spoof=1" y no sigue otro caracter.
static bool read_spoof(void)
{
    static char b[512];
    int32_t fd = sceKernelOpen(CFG_PATH, 0, 0);
    if (fd < 0) { mw_line(mw.now_us()); mw_s("ERROR al abrir config.txt -> "); mw_x((uint32_t)fd); mw_s("; spoof=0\n"); mw_flush(); return false; }
    int64_t n = (int64_t)sceKernelRead(fd, b, sizeof(b) - 1);
    sceKernelClose(fd);
    if (n < 0) { say("ERROR al leer config.txt; spoof=0"); return false; }
    b[n] = 0;
    bool on = cfg_spoof(b);
#ifdef PARTIDA
    for (const char *q = b; *q; q++) if ((q == b || q[-1] == '\n') && !strncmp(q, "acentos=0", 9)) { g_plain = true; say("config: acentos=0"); }
#if defined AC7 && !defined FARPOINT
    for (const char *q = b; *q; q++) if ((q == b || q[-1] == '\n') && !strncmp(q, "ritmo=30", 8)) { rt_cfg = false; say("config: ritmo=30, el juego se queda a 30"); }
#endif
    for (const char *q = b; *q; q++) if ((q == b || q[-1] == '\n') && !strncmp(q, "reparto=2", 9)) { cad_alt = 2; say("config: reparto=2, los primeros 4 minutos de VR alternan el envio a golpes y el repartido"); }
#endif
#ifdef FARPOINT
    for (const char *q = b; *q; q++) if ((q == b || q[-1] == '\n') && !strncmp(q, "arma=", 5)) { fo_gun_cfg(q + 5); mw_line(mw.now_us()); mw_s("config: arma, inclinacion="); if (fo_gun[0] < 0) mw_c('-'); mw_u((uint64_t)(fo_gun[0] < 0 ? -fo_gun[0] : fo_gun[0])); mw_s(" grados, abajo="); mw_u((uint64_t)fo_gun[1]); mw_s(" cm, delante="); mw_u((uint64_t)fo_gun[2]); mw_s(" cm\n"); mw_flush(); }
#endif
#ifdef FARPOINT
    for (const char *q = b; *q; q++) if ((q == b || q[-1] == '\n') && !strncmp(q, "manoizq=", 8)) iz_cfg(q + 8);
    mw_line(mw.now_us()); mw_s("config: mano izquierda ="); for (int i = 0; i < IZ_CFG; i++) { mw_c(i ? ',' : ' '); if (iz_c[i] < 0) mw_c('-'); mw_u((uint64_t)(iz_c[i] < 0 ? -iz_c[i] : iz_c[i])); } mw_c('\n'); mw_flush();
#endif
    say(on ? "config: spoof=1 (load y venc se ignoran)" : "config: spoof=0, no se cambia ninguna respuesta (load y venc se ignoran)");
    return on;
}

// Usuario con sesion iniciada, segun la libreria que ya tiene cargada el juego.
static bool get_user(uint32_t *user)
{
    int32_t h = mw_find("libSceUserService"), id = -1;
    void *p = NULL;
    int32_t r = h < 0 ? h : sceKernelDlsym(h, "sceUserServiceGetInitialUser", &p);
    if (r >= 0 && p) r = ((int32_t (*)(int32_t *))p)(&id);
    mw_line(mw.now_us());
    if (r < 0 || !p || id < 0) { mw_s("ERROR usuario -> "); mw_x((uint32_t)r); mw_c('\n'); mw_flush(); return false; }
    mw_s("usuario con sesion iniciada: "); mw_x((uint32_t)id); mw_c('\n'); mw_flush();
    *user = (uint32_t)id;
    return true;
}

// Un solo intento por autorizacion: si el archivo ya existe, no se finge.
static bool fake_prepare(uint32_t *user)
{
    if (!hs_f[HS_INFO_FN].slots) { say("ERROR no hay gancho en sceHmdGetDeviceInformation"); return false; }
    if (!hs_f[SM_LOAD].slots) { say("ERROR no hay gancho en sceSysmoduleLoadModule: no se podria fingir la ventana"); return false; }
    if (!hs_f[OB_CAMERA].slots) { say("ERROR no hay gancho en sceCameraIsAttached: no se podria fingir la camara"); return false; }
    if (!hs_f[HS_OPEN_FN].slots) { say("ERROR no hay gancho en sceHmdOpen: no se veria el resultado"); return false; }
    if (!hs_f[HS_BYH_FN].slots) { say("ERROR no hay gancho en sceHmdGetDeviceInformationByHandle"); return false; }
    if (!hs_f[OB_FIRST + OB_FOV].slots) { say("ERROR no hay gancho en sceHmdGetFieldOfView"); return false; }
#ifdef FARPOINT
    if (!hs_f[FO_FIRST + FO_OVER].slots) { say("ERROR no hay gancho en sceHmdReprojectionStartWithOverlay"); return false; }
#endif
    // Sin todos estos ganchos el modo VR podria llegar al sistema: no se finge ni el visor.
    for (int i = OB_FIRST; i < OB_FIRST + OB_N; i++)
        if (ob_need(i) && !hs_f[i].slots) { mw_line(mw.now_us()); mw_s("ERROR no hay gancho en "); mw_s(hs_f[i].name); mw_c('\n'); mw_flush(); return false; }
    if (!get_user(user)) return false;
#ifndef PARTIDA
    int32_t fd = sceKernelOpen(USED_PATH, K_O_WRONLY | K_O_CREAT | K_O_EXCL, 0777);
    if (fd < 0) { mw_line(mw.now_us()); mw_s("spoof_usado_" VER_TAG ".txt ya existe o no se puede crear -> "); mw_x((uint32_t)fd); mw_c('\n'); mw_flush(); return false; }
    sceKernelWrite(fd, "usado\n", 6);
    sceKernelFsync(fd);
    sceKernelClose(fd);
#endif
    return true;
}
#ifdef PARTIDA
// Marca del seguro: una letra y su explicacion, siempre el mismo largo y sin vaciar antes el archivo, para que un corte no lo deje vacio.
static int mark_load(void)
{
    char b[4] = { 0 }; int32_t fd = sceKernelOpen(MARK_PATH, 0, 0);
    if (fd < 0) return (uint32_t)fd == 0x80020002u ? 0 : -1;      // no existe
    int64_t n = (int64_t)sceKernelRead(fd, b, 1); sceKernelClose(fd); return n == 1 ? b[0] : -1;
}
static bool mark_save(char c)
{
    static char b[] = "?  marca de TwinFrameXR: ver seguro.h\n"; int32_t fd = sceKernelOpen(MARK_PATH, K_O_WRONLY | K_O_CREAT, 0777);
    bool ok = fd >= 0; b[0] = c; if (ok) { ok = sceKernelWrite(fd, b, sizeof b - 1) == (int64_t)sizeof b - 1; ok = sceKernelFsync(fd) >= 0 && ok; sceKernelClose(fd); }
    mw_line(mw.now_us()); mw_s(ok ? "SEGURO: marca " : "SEGURO: ERROR al escribir la marca "); mw_c(c); mw_c('\n'); mw_flush(); return ok;
}
#endif

#ifdef FARPOINT
#define IZQ_PATH DATA_DIR "/mano_izq.txt"       // farpoint_izq.h
static int izq_load(void)
{
    char b[4] = { 0 }; int32_t fd = sceKernelOpen(IZQ_PATH, 0, 0); if (fd < 0) return (uint32_t)fd == 0x80020002u ? 0 : -1;
    int64_t n = (int64_t)sceKernelRead(fd, b, 1); sceKernelClose(fd); return n == 1 ? b[0] : -1;
}
static bool izq_save(char c)
{
    char b[] = "?  mano izquierda: ver farpoint_izq.h\n"; int32_t fd = sceKernelOpen(IZQ_PATH, K_O_WRONLY | K_O_CREAT, 0777);
    bool ok = fd >= 0; b[0] = c; if (ok) { ok = sceKernelWrite(fd, b, sizeof b - 1) == (int64_t)sizeof b - 1; ok = sceKernelFsync(fd) >= 0 && ok; sceKernelClose(fd); }
    return ok;
}
#endif
static void summary(const char *title) { mw_summary(title); hs_summary(); }

static void *attr_entry watch_thread(void *arg)
{
    say("hilo de observacion en marcha");
    uint64_t start = mw.now_us(), next = start + SUMMARY_US, poll = start + POLL_US;
    while (!g_stop) {
        uint64_t t = mw.now_us();
#ifdef FARPOINT
        bool fast = (hs_mod[HS_HMD] < 0 || (fp_st != FP_OFF && !md_quiet && hs_mod[HS_DIALOG] < 0)) && t - start < FAST_LIMIT;      // tambien hasta que cargue la ventana, que se abre enseguida
#else
        bool fast = hs_mod[HS_HMD] < 0 && t - start < FAST_LIMIT;
#endif
        sceKernelUsleep(fast ? FAST_US : md_quiet ? SLOW_US : fp_st == FP_FAKE || vr_busy() || md_writing() ? FAKE_US : SLOW_US);
        if (g_stop) break;
        t = mw.now_us();
        uint32_t rq = hs_request();   // un hilo del juego espera los ganchos de la ventana
        if (rq || (t >= poll && !md_quiet) || ((fast || (fp_st == FP_FAKE && !md_quiet)) && mw_has_new())) { mw_poll(); poll = t + POLL_US; }
        hs_update_lib(HS_HMD, mw_find(hs_libname[HS_HMD]));
        static int trk_try;           // 5 vistazos como mucho, solo lectura
        int32_t trk = fp_st != FP_OFF && hs_mod[HS_HMD] < 0 && trk_try < 5 ? mw_find(hs_libname[HS_TRACKER]) : -1;
        if (trk >= 0) trk_try = inv_tracker(trk, (const uint64_t (*)[2])g_seg, g_nseg) ? 5 : trk_try + 1;
#ifdef FARPOINT      // FP_obs1: el juego carga la ventana unos ms despues de libSceHmd. Quien la carga tiene que esperarnos: su gancho se pone antes que ninguno.
        if (fp_st != FP_OFF) hs_update_lib(HS_SYSMODULE, mw_find(hs_libname[HS_SYSMODULE]));
#endif
        // Con spoof=0 no se observa nada de esto.
        if (fp_st != FP_OFF && hs_mod[HS_HMD] >= 0) {
            static const int extra[] = { HS_SYSMODULE, HS_TRACKER, HS_CAMERA, HS_VIDEO, HS_USER, HS_GNM,
#ifdef CADENA
                HS_AUDIO, HS_PAD,
#ifdef AC7
                HS_KERNEL,
#ifdef FARPOINT
                HS_AUDIO3D,
#endif
#endif
#endif
            };
            for (size_t i = 0; i < sizeof extra / sizeof *extra; i++) hs_update_lib(extra[i], mw_find(hs_libname[extra[i]]));
        }
        hs_update_lib(HS_DIALOG, mw_find(hs_libname[HS_DIALOG]));
        hs_tick((const uint64_t (*)[2])g_seg, g_nseg);
        if (hs_mod[HS_DIALOG] == mw_find(hs_libname[HS_DIALOG]) && hs_mod[HS_TRACKER] == mw_find(hs_libname[HS_TRACKER])) hs_done(rq);   // si no, se reintenta en la vuelta siguiente
        vr_tick();
        fp_tick(hs_rate_tick());
#ifdef PARTIDA
        static uint64_t ended; static bool told;      // aviso de que ya se puede cerrar: medida guardada y 5 s de margen
        if (fp_st == FP_DONE && !ended) ended = t;
        if (ended && !told && !md_on && !md_writing() && t - ended > 5000000) { told = true; say("VR TERMINADA: ya se puede cerrar el juego"); notify(TX_DONE); }
#endif
        static uint32_t inv_done;     // VrTracker solo esta cargada un instante, al arrancar
        uint32_t want = (hs_mod[HS_TRACKER] >= 0 ? 1u << HS_TRACKER : 0)
                      | (fp_st == FP_COUNT ? 1u << HS_HMD | 1u << HS_CAMERA | 1u << HS_VIDEO | 1u << HS_USER : 0);
        if (want & ~inv_done) { inv_run(want & ~inv_done, (const uint64_t (*)[2])g_seg, g_nseg); inv_done |= want; }
        t = mw.now_us();
        if (t - start >= WATCH_US) break;
        if (t >= next && !(hs_faking() && vr_real_first) && !md_writing()) {   // nunca en medio de la medida
            summary("RESUMEN PARCIAL"); static uint64_t gap = SUMMARY_US; next = t + gap; if (gap < 1800000000ull) gap *= 2; }      // cada vez mas de tarde en tarde: el registro no crece sin fin
    }
    hs_remove(g_stop);
    if (g_stop) summary("RESUMEN AL DESCARGAR EL PLUGIN");
    else {
        summary("RESUMEN FINAL");
        say("FIN: observacion completa");
#ifndef PARTIDA
        notify("psvr_probe " PLUGIN_VER ": observacion terminada\nYa puedes cerrar el juego");
#endif
        while (!g_stop && hs_fake_ever) { vr_tick(); sceKernelUsleep(vr_busy() ? FAKE_US : SLOW_US); }   // etiquetas y salida
    }
    return NULL;
}

// Hilo que vigila etiquetas e imagenes cada 0,1 ms en los tramos de registro completo. Solo lee.
static OrbisPthread g_poll;
static bool g_pollOk;
static void *attr_entry poll_thread(void *arg)
{
    while (!g_stop) { gj_poll(); uint32_t us = md_poll(); gj_poll(); sceKernelUsleep(gj_state == GJ_WAIT && us > 1000 ? 1000 : us); }
    return NULL;
}
#ifndef CADENA
// Diario de ordenes: archivo propio, creado de nuevo, sincronizado en cada apunte.
static int32_t g_jfd = -1; static OrbisPthread g_log; static bool g_logOk;
static int32_t gj_disk_write(const char *b, uint32_t n) { return g_jfd < 0 || md_write_file(g_jfd, b, n) < 0 || sceKernelFsync(g_jfd) < 0 ? -1 : 0; }
static void *log_thread(void *arg) { (void)arg; while (!g_stop) sceKernelUsleep(gj_log()); return NULL; }
static bool start_log_thread(void)
{
    g_jfd = sceKernelOpen(DATA_DIR "/ordenes_" VER_TAG ".txt", K_O_WRONLY | K_O_CREAT | K_O_EXCL, 0777);
    if (g_jfd >= 0) { gj_disk = gj_disk_write;
        OrbisPthreadAttr attr; struct sched_param sp;
        if (scePthreadAttrInit(&attr) >= 0) {
            memset(&sp, 0, sizeof(sp)); sp.sched_priority = 700;
            scePthreadAttrSetstacksize(&attr, 64 * 1024); scePthreadAttrSetinheritsched(&attr, 0); scePthreadAttrSetschedparam(&attr, &sp);
            g_logOk = scePthreadCreate(&g_log, &attr, log_thread, NULL, "psvr_probe_log") == 0;
            scePthreadAttrDestroy(&attr);
        }
    }
    say(g_logOk ? "diario de ordenes: en marcha" : "ERROR diario de ordenes: no se finge");
    return g_logOk;
}
#endif
static __attribute__((unused)) void start_poll_thread(void)
{
    OrbisPthreadAttr attr; struct sched_param sp;
    if (scePthreadAttrInit(&attr) < 0) return;
    memset(&sp, 0, sizeof(sp)); sp.sched_priority = 700;
    scePthreadAttrSetstacksize(&attr, 64 * 1024);
    scePthreadAttrSetinheritsched(&attr, 0);
    scePthreadAttrSetschedparam(&attr, &sp);
    g_pollOk = scePthreadCreate(&g_poll, &attr, poll_thread, NULL, "psvr_probe_med") == 0;
    scePthreadAttrDestroy(&attr);
    say(g_pollOk ? "hilo de vigilancia: en marcha" : "ERROR hilo de vigilancia");
}

#ifdef CADENA
// --- red (libSceNet que ya usa el juego) y hilos de la cadena ---
typedef struct { uint8_t len, family; uint16_t port; uint32_t ip; uint16_t vport; uint8_t zero[6]; } net_addr;
static int32_t (*n_socket)(const char *, int32_t, int32_t, int32_t), (*n_bind)(int32_t, const void *, uint32_t), (*n_opt)(int32_t, int32_t, int32_t, const void *, uint32_t),
               (*n_sendto)(int32_t, const void *, size_t, int32_t, const void *, uint32_t), (*n_recvfrom)(int32_t, void *, size_t, int32_t, void *, uint32_t *), (*n_close)(int32_t);
static volatile int32_t g_sock = -1;
static int32_t net_recv(void *b, uint32_t n, uint32_t *ip, uint16_t *port)
{
    net_addr a; uint32_t l = sizeof a; memset(&a, 0, sizeof a);
    if (g_sock < 0) return -1;
    int32_t r = n_recvfrom(g_sock, b, n, 0, &a, &l); *ip = a.ip; *port = a.port; return r;
}
static int32_t net_send(const void *b, uint32_t n, uint32_t ip, uint16_t port)
{
    net_addr a; memset(&a, 0, sizeof a); a.len = sizeof a; a.family = 2; a.port = port; a.ip = ip;
    return g_sock < 0 ? -1 : n_sendto(g_sock, b, n, 0, &a, sizeof a);
}
static bool net_open(void)
{
    int32_t h = mw_find("libSceNet");
    if (h < 0) return false;
    static const struct { const char *n; void **p; } f[] = { { "sceNetSocket", (void **)&n_socket }, { "sceNetBind", (void **)&n_bind }, { "sceNetSetsockopt", (void **)&n_opt }, { "sceNetSendto", (void **)&n_sendto },
        { "sceNetRecvfrom", (void **)&n_recvfrom }, { "sceNetSocketClose", (void **)&n_close } };
    for (int i = 0; i < 6; i++) if (sceKernelDlsym(h, f[i].n, f[i].p) < 0 || !*f[i].p) return false;
    int32_t s = n_socket("psvr_probe", 2, 2, 0), one = 1, big = 512 * 1024, r = s;
    if (s >= 0) {
        net_addr a; memset(&a, 0, sizeof a); a.len = sizeof a; a.family = 2; a.port = __builtin_bswap16(CAD_PORT);
        r = n_opt(s, 0xffff, 0x1200, &one, 4);                         // sin espera; sin esto el hilo se quedaria parado
        n_opt(s, 0xffff, 0x1001, &big, 4);                              // memoria de envio
        if (r >= 0) r = n_bind(s, &a, sizeof a);
        if (r < 0) n_close(s); else g_sock = s;
    }
    static int32_t shown = 1; if (r != shown) { shown = r; mw_line(mw.now_us()); mw_s("RED: puerto UDP 9777 -> "); mw_x((uint32_t)r); mw_s(r < 0 ? " ERROR, se reintenta\n" : " abierto\n"); mw_flush(); }
    return r >= 0;
}
static OrbisPthread g_cad[4]; static int g_ncad; static bool g_alone;      // g_alone: solo el hilo de red, para contarle a la Quest por que no hay VR
static void *attr_entry net_thread(void *arg)
{
    if (g_alone) sceKernelUsleep(3000000);      // que plugin_load acabe de escribir
    while (!g_stop) { if (g_alone) mw_poll(); if (net_open()) break; sceKernelUsleep(1000000); }
#ifdef PARTIDA
    while (!g_stop) {
        cad_listen(); sn_send(); pm_send(); cad_status_tick(); lw_tick(cad_code); sceKernelUsleep(g_alone ? 5000 : 1000);
        if (cad_code == CS_LOCK && cad_rearm_n >= 3 && sg_free()) { cad_code = CS_REARMED; say("SEGURO quitado desde la Quest: vale para el siguiente arranque"); notify(TX_REARMED); }
    }
#endif
    while (!g_stop) { cad_listen(); sn_send(); pm_send(); sceKernelUsleep(1000); }      // la cabeza primero; despues, el sonido
    if (g_sock >= 0) { int32_t s = g_sock; g_sock = -1; n_close(s); }
    return NULL;
}
static void *attr_entry read_thread(void *arg) { while (!g_stop) { uint32_t us = cad_worker(); if (us) sceKernelUsleep(us); } return NULL; }
static bool start_chain(void)
{
    cad.recv = net_recv; cad.send = net_send;
    for (int i = 0; i < (g_alone ? 1 : 4); i++) {
        OrbisPthreadAttr attr; struct sched_param sp;
        if (scePthreadAttrInit(&attr) < 0) return false;
        memset(&sp, 0, sizeof(sp)); sp.sched_priority = 700;            // por debajo de los hilos del juego
        scePthreadAttrSetstacksize(&attr, 64 * 1024); scePthreadAttrSetinheritsched(&attr, 0); scePthreadAttrSetschedparam(&attr, &sp);
        bool ok = scePthreadCreate(&g_cad[i], &attr, i ? read_thread : net_thread, NULL, "psvr_probe_cad") == 0;
        scePthreadAttrDestroy(&attr);
        if (!ok) return false;
        g_ncad++;
    }
    say(g_alone ? "cadena: solo el hilo de red" : "cadena: 1 hilo de red y 3 de lectura en marcha");
    return true;
}
#endif

static bool start_thread(void)
{
    OrbisPthreadAttr attr;
    int32_t r = scePthreadAttrInit(&attr);
    if (r < 0) { mw_line(mw.now_us()); mw_s("ERROR scePthreadAttrInit -> "); mw_x((uint32_t)r); mw_c('\n'); mw_flush(); return false; }
    struct sched_param sp;
    memset(&sp, 0, sizeof(sp));
    sp.sched_priority = PRIO_LOWEST;
    scePthreadAttrSetstacksize(&attr, 128 * 1024);
    scePthreadAttrSetinheritsched(&attr, 0); // usar la prioridad indicada, no la heredada
    scePthreadAttrSetschedparam(&attr, &sp);
    r = scePthreadCreate(&g_thread, &attr, watch_thread, NULL, "psvr_probe_mod");
    scePthreadAttrDestroy(&attr);
    if (r != 0) { mw_line(mw.now_us()); mw_s("ERROR scePthreadCreate -> "); mw_x((uint32_t)r); mw_c('\n'); mw_flush(); return false; }
    return true;
}

int32_t attr_public attr_entry plugin_load(int32_t argc, const char *argv[])
{
    uint64_t entry_rsp = (uint64_t)__builtin_frame_address(0) + 8;

#ifdef AC7
    { struct proc_info q; memset(&q, 0, sizeof q); if (sys_sdk_proc_info(&q) != 0) return 0; q.titleid[sizeof(q.titleid) - 1] = 0; if (strcmp(q.titleid, pf_list[0].title)) return 0; }      // en otro juego, nada: ni un archivo
    sceKernelMkdir("/data/psvrquest", 0777);
#endif
    sceKernelMkdir(DATA_DIR, 0777);
    sceKernelRename(OUT_PATH, OUT_PREV);
    g_fd = sceKernelOpen(OUT_PATH, K_O_WRONLY | K_O_CREAT | K_O_TRUNC | K_O_APPEND, 0777);
    if (g_fd < 0) {
#ifdef PARTIDA
        notify(TX_ERROR);
#else
        notify("psvr_probe " PLUGIN_VER ": ERROR, no se pudo crear hmd.txt");
#endif
        return 0;
    }

    mw.list_pub = list_pub;
    mw.info_pub = info_pub;
    mw.now_us = sceKernelGetProcessTime;
    hs.disk = out_emit;
    mw.emit = md_emit;

    say("psvr_probe v" PLUGIN_VER " observa libSceHmd; solo cambia respuestas si spoof=1");
    mw_line(mw.now_us()); mw_s("pila de entrada mod16="); mw_u(entry_rsp & 0xf); mw_c('\n'); mw_flush();
    struct proc_info pi;
    memset(&pi, 0, sizeof(pi));
    int r = sys_sdk_proc_info(&pi);
    pi.titleid[sizeof(pi.titleid) - 1] = 0;
    mw_line(mw.now_us()); mw_s("proceso: "); mw_s(r == 0 ? pi.titleid : "ERROR al consultarlo"); pi.version[sizeof(pi.version) - 1] = 0; if (r == 0) { mw_s(" version="); mw_s(pi.version); } mw_c('\n'); mw_flush();

    resolve_internal();
    say("leyenda visto_por: P=lista publica, I=lista interna, B=barrido por numero");
    hs.symbol = hs_symbol;
    hs.range = hs_range;
    hs.protect = hs_protect;
    hs.now_us = sceKernelGetProcessTime;
    hs.emit_now = md_emit;
    hs.sleep_us = sleep_us;
    hs.wake = hs_wake;
#ifdef AC7
    hs.self = hs_self; hs.tname = hs_tname;
#endif
    hs.gpu_mem = hs_gpu_mem;
    fp.notify = notify;
    fp.prepare = fake_prepare;
    fp.memory = md_memory;
    hs.unix_us = unix_us;
    hs.file_open = md_open_file;
    hs.file_write = md_write_file;
    hs.file_close = md_close_file;
    mw_poll();
    read_eboot_segments();
    bool spoof = read_spoof();
#ifdef PARTIDA
    if (spoof) {
        // Otro juego u otra version, o seguro puesto: ningun gancho y ningun hilo de observacion; el juego va como sin plugin. Solo queda la red, para decirselo a la Quest.
        sg.load = mark_load; sg.save = mark_save;
#ifdef FARPOINT
        iz_m.load = izq_load; iz_m.save = izq_save;
#endif
        int w = r == 0 ? pf_check(pi.titleid, g_kb, g_nkb) : PF_TITLE; const char *why = NULL;
        if (w != PF_OK) { cad_code = CS_OTHER; why = w == PF_TITLE ? "PERFIL: este juego no esta en la lista; no se toca nada" : "PERFIL: version del juego no probada; no se toca nada"; }
        else if (!sg_start()) { cad_code = sg_phase == 'F' ? CS_LOCK : CS_ERROR; why = sg_phase == 'F' ? "SEGURO puesto: la vez anterior el juego se corto; no se toca nada" : "SEGURO: no se puede escribir la marca; no se toca nada"; }
        if (why) {
            say(why); g_alone = true; if (w != PF_TITLE) start_chain();
            notify(cad_code == CS_LOCK ? TX_LOCK : cad_code == CS_ERROR ? TX_ERROR : TX_OTHER);
            return 0;
        }
        mw_line(mw.now_us()); mw_s("PERFIL: "); mw_s(pf->name); mw_s(", version probada\n"); mw_flush();
    }
#endif
#ifdef CADENA
    fp_init(spoof && start_chain());       // aqui no hay hilo de vigilancia
#else
    if (spoof) start_poll_thread();
    fp_init(spoof && g_pollOk && start_log_thread());
#endif

    g_threadOk = start_thread();
#ifdef PARTIDA
    if (g_threadOk && spoof) { notify(TX_OPEN); return 0; }
    if (!spoof) return 0;            // desactivado en config.txt: ni un aviso
    notify(TX_ERROR); return 0;
#else
    notify(g_threadOk && spoof ? "psvr_probe " PLUGIN_VER ": spoof=1\nVe al menu principal y espera"
                      : g_threadOk ? "psvr_probe " PLUGIN_VER ": observando 5 minutos\nspoof=0: sin fingir visor"
                      : "psvr_probe " PLUGIN_VER ": ERROR al crear el hilo\nSolo hay datos del arranque");
#endif
    return 0;
}

int32_t attr_public attr_entry plugin_unload(int32_t argc, const char *argv[])
{
#ifdef CADENA
    if (g_alone) { g_stop = true; for (int i = 0; i < g_ncad; i++) scePthreadJoin(g_cad[i], NULL); }
#endif
    if (g_threadOk) {
        g_stop = true;                      // el hilo retira los ganchos y sale
        scePthreadJoin(g_thread, NULL);
        if (g_pollOk) scePthreadJoin(g_poll, NULL);
#ifndef CADENA
        if (g_logOk) scePthreadJoin(g_log, NULL);
        if (g_jfd >= 0) { sceKernelClose(g_jfd); g_jfd = -1; }
#endif
#ifdef CADENA
        for (int i = 0; i < g_ncad; i++) scePthreadJoin(g_cad[i], NULL);
#endif
        g_threadOk = false;
        // No descargar el codigo mientras algun hilo del juego este en un gancho.
        for (int i = 0; i < 200 && __atomic_load_n(&hs_inside, __ATOMIC_ACQUIRE) > 0; i++) sceKernelUsleep(5000);
        sceKernelUsleep(20000);
    }
    if (g_fd >= 0) { sceKernelClose(g_fd); g_fd = -1; }
    return 0;
}

int32_t attr_module_hidden module_start(int64_t argc, const void *args) { return 0; }
int32_t attr_module_hidden module_stop(int64_t argc, const void *args)  { return 0; }