// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// observe.h: funciones que se observan (v1.23). Lo incluye hookslots.h.
//
// La llamada pasa a la libreria real con los mismos argumentos y se devuelve su
// respuesta completa; nada de lo que hay aqui escribe en memoria del juego.
// Excepciones, solo mientras se finge:
//  - la camara entera se contesta aqui, sin llamar a la real, y la cabeza simulada (camhead.h).
//  - sceHmdGetFieldOfView y sceHmdGet2DEyeOffset dan sus datos si el identificador es el
//    vigente, la real contesto 0x81110003 y el destino se puede escribir (v1.19).
//  - Modo de video VR e inicio de la reproyeccion: no llegan a la real (v1.20, vrmode.h).
// El registro guarda la respuesta real y, aparte, la entregada.
//
// Se anota: las 4 primeras llamadas de cada funcion, cada cambio de respuesta y las
// 2 primeras de cada "hueco" (desde que el juego cierra una ventana de configuracion
// hasta que abre la siguiente). Va por la cola sin bloqueos, que se vacia cada 5 ms
// mientras se finge.
//
// Solo hay funciones cuya firma completa consta en shadPS4 u OpenOrbis (enteros y
// punteros, 6 argumentos como mucho). Fuera quedan las que las fuentes declaran sin
// argumentos o contradicen (p. ej. sceUserServiceGetForegroundUser): de esas solo
// se comprueba si el juego las importa (inventario).
#pragma once
#define OB_FIRST 13
#define OB_N     64
#define OB_LOG_FIRST 4
#define OB_LOG_GAP   2
#define OB_MAX_CHANGES 200   // por funcion, para no llenar el disco si alterna

typedef struct { const char *args; int out; int words; } ob_kind;   // i = entero, p = puntero, n = numero que cambia siempre
static const ob_kind ob_k[OB_N] = {
    { "i", -1, 0 },           // sceCameraIsAttached
    { "iiip", -1, 0 },        // sceCameraOpen
    { "i", -1, 0 },           // sceCameraClose
    { "ip", 1, 3 },          // sceCameraGetDeviceInfo
    { "ip", -1, 0 },          // sceCameraGetConfig
    { "ip", -1, 0 },          // sceCameraStart
    { "i", -1, 0 },           // sceCameraStop
    { "pp", 1, 7 },          // sceVrTrackerQueryMemory
    { "p", -1, 0 },           // sceVrTrackerInit
    { "ii", -1, 0 },          // sceVrTrackerRegisterDevice
    { "ii", -1, 0 },          // sceVrTrackerRegisterDevice2
    { "i", -1, 0 },           // sceVrTrackerUnregisterDevice
    { "", -1, 0 },            // sceVrTrackerTerm
    { "i", -1, 0 },           // sceHmdClose
    { "", -1, 0 },            // sceHmdTerminate
    { "ip", 1, 4 },          // sceHmdGetFieldOfView
    { "ipp", 1, 3 },         // sceHmdGet2DEyeOffset
    { "iiip", -1, 0 },        // sceVideoOutOpen
    { "i", -1, 0 },           // sceVideoOutClose
    { "ip", 1, 8 },          // sceVideoOutGetResolutionStatus
    { "ii", -1, 0 },          // sceVideoOutSetFlipRate
    { "p", 0, 1 },           // sceUserServiceGetInitialUser
    { "p", 0, 4 },           // sceUserServiceGetLoginUserIdList
    { "p", 0, 2 },           // sceUserServiceGetEvent
    { "i", -1, 0 },           // sceSysmoduleIsLoaded
    { "i", -1, 0 },           // sceSysmoduleUnloadModule
    { "ip", 1, 2 },          // sceVideoOutGetDeviceCapabilityInfo_: u64 capability
    { "iipp", 2, 4 },        // sceVideoOutConfigureOutputMode_: "salida" = 16 bytes del modo pedido (entrada)
    { "pip", -1, 0 },         // sceHmdReprojectionInitialize
    { "iiip", -1, 0 },        // sceHmdReprojectionSetDisplayBuffers
#ifdef FARPOINT
    { "pipp", -1, 0 },        // sceHmdReprojectionStartMultilayer(capas, cuantas, comun, postura, flip, opcion)
#elif defined AC7
    { "pipn", -1, 0 },        // sceHmdReprojectionStartMultilayer2(capas, cuantas, comun, flip, opcion)
#else
    { "ppnp", -1, 0 },        // sceHmdReprojectionStart
#endif
    { "", -1, 0 },            // sceHmdReprojectionStop
    { "", -1, 0 },            // sceHmdReprojectionFinalize
    { "", -1, 0 },            // sceHmdReprojectionUnsetDisplayBuffers
    { "pi", -1, 0 },          // sceHmdReprojectionSetUserEventStart
    // v1.19
    { "ip",      -1, 0 },        // sceHmdReprojectionAddDisplayBuffer
    { "",        -1, 0 },        // sceHmdReprojectionClearUserEventStart
    { "",        -1, 0 },        // sceHmdReprojectionQueryGarlicBuffAlign
    { "",        -1, 0 },        // sceHmdReprojectionQueryGarlicBuffSize
    { "",        -1, 0 },        // sceHmdReprojectionQueryOnionBuffAlign
    { "",        -1, 0 },        // sceHmdReprojectionQueryOnionBuffSize
    { "pnp",     -1, 0 },        // sceHmdReprojectionStart2dVr
    { "ip",      -1, 0 },        // sceCameraGetFrameData
    { "ip",      -1, 0 },        // sceCameraSetConfig
    { "ip",      -1, 0 },        // sceCameraSetVideoSync
    { "pi",      -1, 0 },        // sceVideoOutModeSetAny_
    { "p",       -1, 0 },        // sceVrTrackerCpuProcess
    { "p",       -1, 0 },        // sceVrTrackerGetPlayAreaWarningInfo
    { "pp",      -1, 0 },        // sceVrTrackerGetResult
    { "p",       0, 2 },         // sceVrTrackerGetTime
    { "p",       -1, 0 },        // sceVrTrackerGpuSubmit
    { "p",       -1, 0 },        // sceVrTrackerGpuWait
    { "",        -1, 0 },        // sceVrTrackerGpuWaitAndCpuProcess
    { "p",       -1, 0 },        // sceVrTrackerNotifyEndOfCpuProcess
    { "p",       -1, 0 },        // sceVrTrackerRecalibrate
    { "iiii",    -1, 0 },        // sceVrTrackerRegisterDeviceInternal
    { "",        -1, 0 },        // sceVrTrackerResetAll
    { "ii",      -1, 0 },        // sceVrTrackerResetOrientationRelative
    { "ii",      -1, 0 },        // sceVrTrackerSetDurationUntilStatusNotTracking
    { "p",       -1, 0 },        // sceVrTrackerUpdateMotionSensorData
    // v1.20: de cada fotograma
    { "ip",      -1, 0 },        // sceVideoOutGetFlipStatus
    { "ip",      -1, 0 },        // sceVideoOutGetVblankStatus
    { "i",       -1, 0 },        // sceVideoOutWaitVblank
    { "iiin",    -1, 0 },        // sceVideoOutSubmitFlip
};
static volatile uint32_t ob_gap;                 // impar = dentro de un hueco
static volatile uint32_t ob_changes[OB_N];
static volatile uint32_t ob_gap_calls[OB_N];     // llamadas dentro de huecos
static volatile uint32_t ob_gap_seen[OB_N];      // hueco << 8 | anotadas en el
static volatile uint32_t ob_fov_fakes, ob_eye_fakes;
static volatile uint32_t ob_cam_fakes;           // respuestas de camara cambiadas a 1
static volatile uint32_t ob_cam_gaps, ob_cam_last; // huecos distintos en los que se entrego
// v1.18: despues de contestar a la consulta por identificador, las 3 primeras llamadas de
// cada funcion se escriben tambien ANTES de entrar, por si el juego se cierra dentro.
#define OB_HMD_CLOSE 13
#define OB_BIT(i) (1ull << (i))
// Exito: seguimiento (7-10, 46-59), modo de video (27) o reproyeccion (28-30, 34, 35, 41).
#define OB_STAGE (OB_BIT(7) | OB_BIT(8) | OB_BIT(9) | OB_BIT(10) | OB_BIT(27) | OB_BIT(28) | OB_BIT(29) | OB_BIT(30) \
                | OB_BIT(34) | OB_BIT(35) | OB_BIT(41) | OB_BIT(46) | OB_BIT(47) | OB_BIT(48) | OB_BIT(49) | OB_BIT(50) \
                | OB_BIT(51) | OB_BIT(52) | OB_BIT(53) | OB_BIT(54) | OB_BIT(55) | OB_BIT(56) | OB_BIT(57) | OB_BIT(58) \
                | OB_BIT(59))
// Avance parcial: camara, separacion de ojos, capacidad de la TV y consultas previas. El campo de
// vision (15) no esta en ninguna: el juego ya lo pedia en T2h. Cerrar o parar tampoco cuenta.
#define OB_PART (OB_BIT(1) | OB_BIT(3) | OB_BIT(4) | OB_BIT(5) | OB_BIT(16) | OB_BIT(26) | OB_BIT(37) | OB_BIT(38) \
                | OB_BIT(39) | OB_BIT(40) | OB_BIT(42) | OB_BIT(43) | OB_BIT(44) | OB_BIT(45))
#define OB_FOV 15
#define OB_EYE 16
#define OB_E_CLOSE_LIKE (OB_BIT(13) | OB_BIT(14))
#define OB_BUSY  (OB_BIT(0) | OB_BIT(21) | OB_BIT(23) | OB_BIT(60) | OB_BIT(61) | OB_BIT(62) | OB_BIT(63))   // de cada fotograma o ajenas: sin escritura previa
static volatile uint32_t ob_before[OB_N];
enum { OB_RES = 19, OB_MODE = 27, OB_REPINIT = 28, OB_START = 30, OB_STOP = 31, OB_FINAL = 32, OB_EVSET = 34, OB_EVCLR = 36, OB_START2D = 41, OB_FLIPST = 60, OB_WAITVBL = 62, OB_FLIP = 63 };
#define OB_KEEP (OB_BIT(OB_RES) | OB_BIT(OB_MODE) | OB_BIT(OB_START) | OB_BIT(OB_STOP) | OB_BIT(OB_FINAL) | OB_BIT(OB_EVSET) | OB_BIT(OB_EVCLR) | OB_BIT(OB_START2D))
// v1.22: la camara y el trabajo de seguimiento tampoco se sueltan a los 5 minutos: el juego puede tener un identificador fingido.
#define OB_CAMS (OB_BIT(OB_CAM_OPEN) | OB_BIT(OB_CAM_CLOSE) | OB_BIT(OB_CAM_START) | OB_BIT(OB_CAM_FRAME) | OB_BIT(OB_CAM_CONFIG) | OB_BIT(OB_CAM_SYNC))
#ifdef AC7
#define OB_MORE OB_BIT(OB_FLIPST)      // se sigue contestando mientras dure la VR
#else
#define OB_MORE 0ull
#endif
#define OB_KEEP2 (OB_KEEP | OB_CAMS | OB_MORE | OB_BIT(OB_CAM_STOP) | OB_BIT(OB_TRK_CPU) | OB_BIT(OB_TRK_SUBMIT) | OB_BIT(OB_TRK_WAIT))
#ifdef AC7      // el juego no enlaza estas (AC7_obs1): si no puede llamarlas, no hace falta vigilarlas
#define OB_ABSENT (OB_BIT(OB_FINAL) | OB_BIT(OB_EVSET) | OB_BIT(OB_EVCLR) | OB_BIT(OB_CAM_CLOSE))
#else
#define OB_ABSENT 0ull
#endif
static bool ob_need(int i) { return i >= OB_FIRST && i < OB_FIRST + OB_N && (((OB_KEEP | OB_CAMS) & ~OB_ABSENT) >> (i - OB_FIRST) & 1); }   // sin estos ganchos no se finge nada
static bool ob_keep(int i) { return i >= OB_FIRST && i < OB_FIRST + OB_N && (OB_KEEP2 >> (i - OB_FIRST) & 1); }
#define OB_CAMERA OB_FIRST                       // sceCameraIsAttached: s32 (s32 index)

// Funciones que interesan para saber que fallo: visor, su ventana, camara, seguimiento y modo de
// video. Fuera: las de cada fotograma y cerrar o terminar.
static bool hs_track(int i)
{
    if (i == HS_INFO_FN || i >= OB_FIRST + OB_N) return false;
    if (i < OB_FIRST) return hs_f[i].lib == HS_HMD || hs_f[i].lib == HS_DIALOG;
    uint64_t b = OB_BIT(i - OB_FIRST);
    if ((OB_BUSY | OB_E_CLOSE_LIKE) & b) return false;
    return hs_f[i].lib == HS_HMD || hs_f[i].lib == HS_CAMERA || hs_f[i].lib == HS_TRACKER || ((OB_STAGE | OB_PART) & b);
}

// Valores: campo de vision, shadPS4 (comentario: fijo con un visor conectado), AstroQuest y Ghost VR.
// Ojos: 31,5 mm a cada lado, shadPS4 y Ghost VR; en una consola real depende del ajuste del usuario.
static bool ob_data_fake(int k, uint64_t r, uint64_t a1, uint64_t a2, uint64_t a3)
{
    int32_t h = __atomic_load_n(&hs_handle, __ATOMIC_SEQ_CST);
    if ((uint32_t)r != HS_E_HANDLE || h < 0 || (int32_t)a1 != h || !hs_faking()) return false;
    if (k == OB_FOV) {
        if (!hs_can_write(a2, 16)) return false;
        float *f = (float *)a2;
        f[0] = 1.20743f; f[1] = 1.181346f; f[2] = 1.262872f; f[3] = 1.262872f;   // tan_out, tan_in, tan_top, tan_bottom
        __atomic_add_fetch(&ob_fov_fakes, 1, __ATOMIC_SEQ_CST);
    } else {
        if (!hs_can_write(a2, 12) || !hs_can_write(a3, 12)) return false;
        float *f = (float *)a2, *g = (float *)a3;                                // x, y, z; lo reservado no se toca
        f[0] = -0.0315f; f[1] = 0; f[2] = 0;
        g[0] = 0.0315f; g[1] = 0; g[2] = 0;
        __atomic_add_fetch(&ob_eye_fakes, 1, __ATOMIC_SEQ_CST);
    }
    return true;
}

static void ob_gap_begin(void) { uint32_t g = __atomic_load_n(&ob_gap, __ATOMIC_SEQ_CST); if (!(g & 1)) __atomic_store_n(&ob_gap, g + 1, __ATOMIC_SEQ_CST); }
static void ob_gap_end(void)   { uint32_t g = __atomic_load_n(&ob_gap, __ATOMIC_SEQ_CST); if (g & 1) __atomic_store_n(&ob_gap, g + 1, __ATOMIC_SEQ_CST); }

static void tx_ob(hs_txt *x, const hs_event *e)
{
    const ob_kind *k = &ob_k[e->fn - OB_FIRST];
    tx_t(x, e->t); tx_s(x, e->gap & 1 ? "HUECO " : "OBS ");
    if (e->gap & 1) { tx_u(x, e->gap / 2 + 1); tx_c(x, ' '); }
    tx_s(x, hs_f[e->fn].name); tx_s(x, " #"); tx_u(x, e->n); tx_c(x, '(');
    for (int i = 0; k->args[i]; i++) {
        if (i) tx_s(x, ", ");
        if (k->args[i] == 'p') tx_s(x, e->a[i] ? "puntero" : "NULL"); else tx_x(x, (uint32_t)e->a[i]);
    }
    tx_s(x, ") -> "); tx_x(x, (uint32_t)e->ret);
    if (e->has_info) { tx_s(x, " salida="); for (int i = 0; i < k->words; i++) { if (i) tx_c(x, ','); tx_x(x, e->info[i]); } }
    if (e->held) tx_s(x, " RETENIDA: la real no se llamo");
    if (e->faked) tx_s(x, e->fn == OB_FIRST + OB_RES ? " | ENTREGADO: 1920x1080 a la frecuencia VR (fingido)" : e->fn == OB_FIRST + OB_TRK_RESULT ? " | ENTREGADO: 0, cabeza simulada (fingido)" : e->fn == OB_FIRST + OB_TRK_SENSOR ? " | ENTREGADO: 0 (fingido)"
                        : e->fn == OB_FIRST + OB_FOV ? " | ENTREGADO: 0, campo de vision 1.20743/1.181346/1.262872/1.262872 (fingido)"
                        : " | ENTREGADO: 0, ojos -0.0315/+0.0315 m (fingido)");
    tx_s(x, " desde="); tx_x(x, (uint32_t)(e->from - hs_code_base)); tx_c(x, '\n');
}

#ifdef AC7
// sceHmdReprojectionStartMultilayer2. Hechos publicos (Ghost VR, medidos en Ace Combat 7 y en la libreria): hasta 4 capas de 0xa8 bytes, con texturas izq/der en +0,
// muestreador en +0x20, uv izq/der en +0x28 y tipo en +0x78; el comun lleva la etiqueta en +0 y la latencia en +8; el 4.o argumento es el del flip.
// La primera capa es la escena: se pasa a la forma de Start, que ya se sabe tratar. Las demas (avisos, menus encima) solo se cuentan.
static volatile uint32_t ml_n, ml_more, ml_found, ml_far, ml_same, ml_last;
// v0.4: cuanto se ve en una capa: 16x16 puntos de la textura entera, cuantos no son negros ni transparentes. -1: no se puede leer.
static int ml_lit(uint64_t td, bool alpha)
{
    vr_tex v; if ((td & 3) || !vr_can(td, 32, VR_RD, NULL)) return -1;
    vr_decode((const uint32_t *)td, &v); uint32_t pit = v.pitch | (v.tile == 14 ? CAD_THIN : 0); int n = 0;
    if (v.dfmt != 10 || (v.tile != 10 && v.tile != 14) || (v.pitch & 127) || v.pitch < v.w || v.w < 256 || v.h < 256 || (v.addr & 255) || !vr_can(v.addr, (uint64_t)v.pitch * ((v.h + 63) & ~63u) * 4, VR_RD, NULL)) return -1;
    for (uint32_t j = 0; j < 16; j++) for (uint32_t i = 0; i < 16; i++) {
        uint32_t c = *(const volatile uint32_t *)(v.addr + cad_at((2 * i + 1) * v.w / 32, (2 * j + 1) * v.h / 32, pit));
        n += ((c & 255) > 16 || (c >> 8 & 255) > 16 || (c >> 16 & 255) > 16) && (!alpha || c >> 24 > 16);
    }
    return n;
}
// Se manda la escena (capa 0) salvo que este en negro y haya algo en la siguiente: dos veces seguidas, para no ir y venir.
static uint32_t ml_pick(uint64_t ls, uint32_t count, uint32_t n)
{
    static uint32_t now, times, logs; static int a, b;
    if (count < 2) return now = 0;
    if (n % 15 == 1) {
        a = ml_lit(*(const uint64_t *)ls, false); b = ml_lit(*(const uint64_t *)(ls + 0xa8), true);
        uint32_t want = a >= 0 && a < 3 && b >= 5; times = want == now ? 0 : times + 1; bool sw = times >= 2; if (sw) { now = want; times = 0; }
        if ((sw || n < 40 || n % 900 == 1) && logs++ < 80) { hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "CAPAS a la vista: escena="); tx_s(&x, a < 0 ? "?" : ""); tx_u(&x, a < 0 ? 0 : (uint32_t)a); tx_s(&x, "/256 segunda="); tx_s(&x, b < 0 ? "?" : ""); tx_u(&x, b < 0 ? 0 : (uint32_t)b); tx_s(&x, "/256 -> se envia la "); tx_u(&x, now); tx_c(&x, '\n'); hs.emit_now(x.b, x.n); }
    }
    return now;
}
// v0.5: segunda capa. Se mezcla siempre que venga detras de la escena. De 256 puntos: cuantos negros y opacos, con color y transparentes, y con mas color que opacidad.
static void ml_layer(uint64_t ls, uint32_t count, uint32_t pick, uint32_t n)
{
    static uint32_t logs, was = 9; cad_lay.on = false; if (count < 2 || pick) return;
    const uint64_t *m = (const uint64_t *)(ls + 0xa8); if ((m[0] & 3) || !vr_can(m[0], 32, VR_RD, NULL)) return;
    const uint32_t *d = (const uint32_t *)m[0]; vr_decode(d, &cad_lay.t); cad_lay.w3 = d[3]; for (int i = 0; i < 8; i++) cad_lay.uv[i] = ((const float *)(m + 5))[i];
    const vr_tex *v = &cad_lay.t; if (v->dfmt != 10 || (v->tile != 10 && v->tile != 14) || (v->pitch & 127) || v->pitch < v->w || v->w < 256 || v->h < 256 || (v->addr & 255)) return;
    if (n % 15 == 2 || was == 9) {
        uint32_t pit = v->pitch | (v->tile == 14 ? CAD_THIN : 0), solid = 0, ghost = 0, bright = 0, half = 0, lit = 0; if (!vr_can(v->addr, (uint64_t)v->pitch * ((v->h + 63) & ~63u) * 4, VR_RD, NULL)) return;
        for (uint32_t j = 0; j < 16; j++) for (uint32_t i = 0; i < 16; i++) {
            uint32_t c = *(const volatile uint32_t *)(v->addr + cad_at((2 * i + 1) * v->w / 32, (2 * j + 1) * v->h / 32, pit)), a = c >> 24, r = c & 255, g = c >> 8 & 255, b = c >> 16 & 255, x = r > g ? r : g; if (b > x) x = b;
            lit += x > 16; solid += x <= 16 && a > 240; ghost += x > 16 && a <= 16; bright += a > 16 && x > a + 8; half += a > 16 && a <= 240;
        }
        // Casi todo negro y opaco taparia la escena; color sin opacidad no se veria: en los dos casos se suma.
        uint32_t want = solid > 160 || (ghost > 2 && ghost * 2 > lit) ? 2 : bright > 2 && bright * 4 > lit ? 1 : 0; bool some = lit || solid, sw = (some && want != cad_lay.mode) || was == 9; if (some) cad_lay.mode = want; was = 1;      // vacia no dice nada: sigue el modo que tenia
        if ((sw || n % 900 == 2) && logs++ < 80) { hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "SEGUNDA CAPA: de 256 puntos, con_color="); tx_u(&x, lit); tx_s(&x, " negros_opacos="); tx_u(&x, solid); tx_s(&x, " sin_opacidad="); tx_u(&x, ghost); tx_s(&x, " mas_color_que_opacidad="); tx_u(&x, bright); tx_s(&x, " a_medias="); tx_u(&x, half); tx_s(&x, " canales="); tx_x(&x, cad_lay.w3 & 0xfff); tx_s(&x, " -> modo "); tx_u(&x, cad_lay.mode); tx_c(&x, '\n'); hs.emit_now(x.b, x.n); }
    }
    cad_lay.on = true;
}
static volatile uint32_t fl_n;            // imagenes entregadas
static uint32_t fl_images(void) { return fl_n; }
static uint64_t vr_start_ml(uint64_t ls, uint32_t count, uint64_t common, uint64_t flip)
{
    uint32_t n = __atomic_add_fetch(&ml_n, 1, __ATOMIC_RELAXED);
    if ((ls & 7) || (common & 7) || count < 1 || count > 4 || !vr_can(ls, count * 0xa8, VR_RD, NULL) || !vr_can(common, 0x28, VR_RD, NULL)) return vr_start(true, 0, 0, flip);
    union { uint64_t q[12]; uint32_t w[24]; } p; float pose[7]; const uint64_t *l = (const uint64_t *)ls;
    for (int i = 0; i < 12; i++) p.q[i] = 0;
    __atomic_add_fetch(&fl_n, 1, __ATOMIC_RELAXED); es_mark(ES_START, 0);
    { uint32_t k = ml_pick(ls, count, n); ml_layer(ls, count, k, n); const uint64_t *m = (const uint64_t *)(ls + k * 0xa8); p.q[0] = m[0]; p.q[1] = m[1]; p.q[2] = m[4]; for (int i = 0; i < 4; i++) p.q[3 + i] = m[5 + i]; }
    p.q[7] = *(const uint64_t *)common; p.w[16] = *(const uint32_t *)(common + 8);
    int at = cad_pose_ml((const float *)(ls + 0x48), 24, pose, true);
    // v0.4: la primera capa trae en +0x80 un puntero (AC7_vr1). Si no esta la postura en la capa, se busca alli; se copia el contenido al registro unas pocas veces.
    static uint64_t ptex; static float ppose[7]; uint64_t far = *(const uint64_t *)(ls + 0x80), tex0 = 0; bool in = !(far & 3) && far && vr_can(far, 256, VR_RD, NULL);
    if (at < 0 && in) { int k = cad_pose_ml((const float *)far, 64, pose, false); if (k >= 0) { at = 0x100 + k; __atomic_add_fetch(&ml_far, 1, __ATOMIC_RELAXED); } }
    if (in && (n == 4 || n == 5 || n == 600 || n == 601 || n == 3000)) {
        const uint32_t *w = (const uint32_t *)far; for (int j = 0; j < 4; j++) { hs_txt x; x.n = 0; tx_s(&x, j ? "          " : "PUNTERO de la capa:"); for (int i = 0; i < 16; i++) { tx_c(&x, ' '); tx_x(&x, w[j * 16 + i]); } tx_c(&x, '\n'); hs.emit_now(x.b, x.n); }
        hs_txt x; x.n = 0; tx_s(&x, "   postura usada:"); for (int i = 3; i < 7; i++) { tx_c(&x, ' '); union { float f; uint32_t u; } v; v.f = pose[i]; tx_x(&x, v.u); } tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
    }
    // El juego repite la ultima imagen cuando no tiene otra: la misma imagen conserva la postura con que llego.
    if (vr_can(l[0], 32, VR_RD, NULL)) tex0 = *(const uint64_t *)l[0] & 0xffffffffffull;
    if (at < 0 && tex0 && tex0 == ptex) { for (int i = 0; i < 7; i++) pose[i] = ppose[i]; __atomic_add_fetch(&ml_same, 1, __ATOMIC_RELAXED); }
    else for (int i = 0; i < 7; i++) ppose[i] = pose[i];
    ptex = tex0;
    if (at >= 0) __atomic_add_fetch(&ml_found, 1, __ATOMIC_RELAXED);
    if (count > 1) __atomic_add_fetch(&ml_more, 1, __ATOMIC_RELAXED);
    static volatile uint32_t lines; bool change = __atomic_exchange_n(&ml_last, count, __ATOMIC_RELAXED) != count;
    if ((n <= 3 || change || n % 1800 == 0) && __atomic_add_fetch(&lines, 1, __ATOMIC_RELAXED) <= 60) {
        hs_txt x; x.n = 0; tx_t(&x, hs.now_us()); tx_s(&x, "CAPAS #"); tx_u(&x, n); tx_s(&x, " cuantas="); tx_u(&x, count); tx_s(&x, " postura="); if (at >= 0) { tx_s(&x, "en_la_capa+"); tx_x(&x, 0x48 + 4 * (uint32_t)at); } else tx_s(&x, "la_ultima_entregada");
        const uint32_t *c = (const uint32_t *)common; tx_s(&x, " comun="); for (int i = 2; i < 10; i++) { if (i > 2) tx_c(&x, ','); tx_x(&x, c[i]); } tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
        for (uint32_t k = 0; k < count; k++) {
            const uint32_t *w = (const uint32_t *)(ls + k * 0xa8); x.n = 0; tx_s(&x, "   capa "); tx_u(&x, k); tx_s(&x, " tipo="); tx_u(&x, w[30]);
            uint64_t tx = *(const uint64_t *)w; if (!(tx & 3) && vr_can(tx, 32, VR_RD, NULL)) { vr_tex v; vr_decode((const uint32_t *)tx, &v); tx_s(&x, " tamano="); tx_u(&x, v.w); tx_c(&x, 'x'); tx_u(&x, v.h); tx_s(&x, " formato="); tx_u(&x, v.dfmt); tx_s(&x, " organizacion="); tx_u(&x, v.tile); }
            tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
            x.n = 0; tx_s(&x, "     datos:"); for (int i = 10; i < 42; i++) { if (i == 26) { tx_c(&x, '\n'); hs.emit_now(x.b, x.n); x.n = 0; tx_s(&x, "          "); } tx_c(&x, ' '); tx_x(&x, w[i]); } tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
        }
    }
    return vr_start(true, (uint64_t)&p, (uint64_t)pose, flip);
}
#endif
#ifdef FARPOINT
#include "farpoint_mando.h"
static uint64_t fo_start_ml(uint64_t ls, uint32_t count, uint64_t common, uint64_t pose, uint64_t flip);
#endif
static uint64_t ob_pass(int i, uint64_t from, HS_ARGS)
{
    uint64_t k0 = md_tsc(), kr = 0;          // coste propio: todo menos lo que tarde la real
    __atomic_add_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL);
    hs_func *f = &hs_f[i];
    const ob_kind *k = &ob_k[i - OB_FIRST];
    uint32_t n = __atomic_add_fetch(&f->calls, 1, __ATOMIC_RELAXED), gap = __atomic_load_n(&ob_gap, __ATOMIC_ACQUIRE);
    uint64_t a[4] = { a1, a2, a3, a4 };
    bool after = __atomic_load_n(&hs_byh_fakes, __ATOMIC_SEQ_CST) != 0;
    if (after) {
        if (OB_STAGE >> (i - OB_FIRST) & 1) __atomic_add_fetch(&hs_stage, 1, __ATOMIC_SEQ_CST);
        if (OB_PART >> (i - OB_FIRST) & 1) __atomic_add_fetch(&hs_part, 1, __ATOMIC_SEQ_CST);
        if ((OB_STAGE | OB_PART | OB_BIT(OB_FOV)) >> (i - OB_FIRST) & 1) __atomic_add_fetch(&hs_nafter[i], 1, __ATOMIC_RELAXED);
        if (!(OB_BUSY >> (i - OB_FIRST) & 1) && __atomic_load_n(&ob_before[i - OB_FIRST], __ATOMIC_RELAXED) < 3
            && __atomic_add_fetch(&ob_before[i - OB_FIRST], 1, __ATOMIC_RELAXED) <= 3) {
            hs_txt x; x.n = 0;
            tx_t(&x, hs.now_us()); tx_s(&x, "ANTES "); tx_s(&x, f->name); tx_s(&x, " #"); tx_u(&x, n); tx_c(&x, '(');
            for (int j = 0; k->args[j]; j++) {
                if (j) tx_s(&x, ", ");
                if (k->args[j] == 'p') tx_s(&x, a[j] ? "puntero" : "NULL"); else tx_x(&x, (uint32_t)a[j]);
            }
            tx_s(&x, ")\n"); hs.emit_now(x.b, x.n);
        }
    }
    int o = i - OB_FIRST;
    uint64_t r = 0;
    bool held = true;                        // true = no se llama a la real
#ifdef FARPOINT
    (void)vr_start_ml; if (o == OB_START) r = fo_start_ml(a1, (uint32_t)a2, a3, a4, a5);
#elif defined AC7
    if (o == OB_START) r = vr_start_ml(a1, (uint32_t)a2, a3, a4);
#else
    if (o == OB_START) r = vr_start(true, a1, a2, a3);
#endif
    else if (o == OB_START2D) r = vr_start(false, a1, 0, a2);
    else if (!(o == OB_MODE && vr_mode_before(a1, a3, &r)) && !cam_before(o, a1, a2, a3, &r)) {
        held = false;
        if (o == OB_STOP || o == OB_FINAL) vr_stop(o == OB_FINAL);
        if (o == OB_EVCLR) __atomic_store_n(&vr_eq, 0, __ATOMIC_SEQ_CST);
        if (o == OB_REPINIT && vr_can(a1, 40, VR_RD, NULL)) gj_avoid = ((const uint32_t *)a1)[8];   // tuberia que el juego cede a la reproyeccion (AstroQuest hmd.h)
        uint64_t k1 = md_tsc();
        r = f->real(a1, a2, a3, a4, a5, a6);
        kr = md_tsc() - k1;
#ifdef AC7
        if (o == OB_FLIPST) es_mark(ES_STATUS, 0);
#endif
        if (o == OB_WAITVBL) __atomic_add_fetch(&md_vbl, kr, __ATOMIC_RELAXED);
#ifndef PARTIDA
        if ((o == OB_WAITVBL || o == OB_FLIP) && !md_quiet) md_put(o == OB_FLIP ? EV_FLIP : EV_VBL, 0, 0);
#endif
        if (o == OB_EVSET && (int32_t)r >= 0) vr_event_set(a1, a2);
        cam_after(o, r);
    }
    if (i == OB_FIRST + OB_HMD_CLOSE && (int32_t)r >= 0) {   // el identificador deja de valer
        int32_t h = (int32_t)a1;
        if (h >= 0) __atomic_compare_exchange_n(&hs_handle, &h, -1, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
        if (after) __atomic_add_fetch(&hs_closes, 1, __ATOMIC_SEQ_CST);
        if (hs_faking()) __atomic_store_n(&hs_before_close, hs_last_call, __ATOMIC_SEQ_CST);
    }
    bool fake = false;
#ifdef FARPOINT
    if (o == OB_TRK_RESULT) fo_track(r, a1, a2);
    fo_reg(o, r, a1, a2);
#endif
    if (o == OB_TRK_RESULT || o == OB_TRK_SENSOR) fake = head_fake(o, r, a1, a2);
#ifdef FARPOINT
    if (o == OB_TRK_RESULT && !fake) fake = fo_gun_fake(r, a1, a2);
#endif
    if (i == OB_FIRST + OB_FOV || i == OB_FIRST + OB_EYE) fake = ob_data_fake(i - OB_FIRST, r, a1, a2, a3);
    if (o == OB_RES) fake = vr_res_fake(a1, r, a2);
    uint64_t out = fake ? 0 : r;
    hs_note(i, out);
    if (held && i == OB_CAMERA) {
        __atomic_add_fetch(&ob_cam_fakes, 1, __ATOMIC_RELAXED);
        if ((gap & 1) && __atomic_exchange_n(&ob_cam_last, gap, __ATOMIC_SEQ_CST) != gap) __atomic_add_fetch(&ob_cam_gaps, 1, __ATOMIC_SEQ_CST);
    }
    // Si contesto con exito, la estructura de salida esta rellena y es legible.
    const uint32_t *w = k->out >= 0 && (int32_t)r >= 0 ? (const uint32_t *)a[k->out] : NULL;
    uint32_t sig = (uint32_t)r * 2654435761u + 1 + fake;
    if (w) for (int j = 0; j < k->words; j++) sig = (sig ^ w[j]) * 16777619u;
    for (int j = 0; k->args[j]; j++) if (k->args[j] == 'i') sig = (sig ^ (uint32_t)a[j]) * 16777619u;
    bool log = __atomic_exchange_n(&f->last_sig, sig, __ATOMIC_RELAXED) != sig;
    if (log) log = __atomic_add_fetch(&ob_changes[i - OB_FIRST], 1, __ATOMIC_RELAXED) <= OB_MAX_CHANGES;
    log |= n <= OB_LOG_FIRST;
    if (gap & 1) {
        __atomic_add_fetch(&ob_gap_calls[i - OB_FIRST], 1, __ATOMIC_RELAXED);
        uint32_t s = __atomic_load_n(&ob_gap_seen[i - OB_FIRST], __ATOMIC_RELAXED);
        uint32_t c = s >> 8 == gap ? s & 0xff : 0;
        if (c < OB_LOG_GAP) { log = true; __atomic_store_n(&ob_gap_seen[i - OB_FIRST], gap << 8 | (c + 1), __ATOMIC_RELAXED); }
    }
    hs_event *e; uint32_t h;
    if (log && (e = hs_take(&h))) {
        e->fn = i; e->n = n; e->t = hs.now_us(); e->ret = r; e->faked = fake; e->held = held; e->gap = gap; e->from = from;
        for (int j = 0; j < 4; j++) e->a[j] = a[j];
        e->has_info = w != NULL;
        if (w) for (int j = 0; j < k->words; j++) e->info[j] = w[j];
        __atomic_store_n(&e->seq, h + 1, __ATOMIC_RELEASE);
    }
    if (o == OB_RES && fake) vr_res_apply(a2);   // despues de anotar la real
    md_cost(k0, kr);
    __atomic_sub_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL);
    return out;
}
#define OB_DEF(i) static __attribute__((noinline)) uint64_t ob_hook_##i(HS_ARGS) { \
    return ob_pass(OB_FIRST + i, (uint64_t)__builtin_return_address(0), a1, a2, a3, a4, a5, a6); }
OB_DEF(0) OB_DEF(1) OB_DEF(2) OB_DEF(3) OB_DEF(4) OB_DEF(5) OB_DEF(6) OB_DEF(7) OB_DEF(8) OB_DEF(9)
OB_DEF(10) OB_DEF(11) OB_DEF(12) OB_DEF(13) OB_DEF(14) OB_DEF(15) OB_DEF(16) OB_DEF(17) OB_DEF(18) OB_DEF(19)
OB_DEF(20) OB_DEF(21) OB_DEF(22) OB_DEF(23) OB_DEF(24) OB_DEF(25) OB_DEF(26) OB_DEF(27) OB_DEF(28) OB_DEF(29)
OB_DEF(30) OB_DEF(31) OB_DEF(32) OB_DEF(33) OB_DEF(34) OB_DEF(35) OB_DEF(36) OB_DEF(37) OB_DEF(38) OB_DEF(39)
OB_DEF(40) OB_DEF(41) OB_DEF(42) OB_DEF(43) OB_DEF(44) OB_DEF(45) OB_DEF(46) OB_DEF(47) OB_DEF(48) OB_DEF(49)
OB_DEF(50) OB_DEF(51) OB_DEF(52) OB_DEF(53) OB_DEF(54) OB_DEF(55) OB_DEF(56) OB_DEF(57) OB_DEF(58) OB_DEF(59) OB_DEF(60) OB_DEF(61) OB_DEF(62) OB_DEF(63)
#define OB_HOOKS ob_hook_0, ob_hook_1, ob_hook_2, ob_hook_3, ob_hook_4, ob_hook_5, ob_hook_6, ob_hook_7, ob_hook_8, ob_hook_9, ob_hook_10, ob_hook_11, ob_hook_12, ob_hook_13, ob_hook_14, ob_hook_15, ob_hook_16, ob_hook_17, ob_hook_18, ob_hook_19, ob_hook_20, ob_hook_21, ob_hook_22, ob_hook_23, ob_hook_24, ob_hook_25, ob_hook_26, ob_hook_27, ob_hook_28, ob_hook_29, ob_hook_30, ob_hook_31, ob_hook_32, ob_hook_33, ob_hook_34, ob_hook_35, ob_hook_36, ob_hook_37, ob_hook_38, ob_hook_39, ob_hook_40, ob_hook_41, ob_hook_42, ob_hook_43, ob_hook_44, ob_hook_45, ob_hook_46, ob_hook_47, ob_hook_48, ob_hook_49, ob_hook_50, ob_hook_51, ob_hook_52, ob_hook_53, ob_hook_54, ob_hook_55, ob_hook_56, ob_hook_57, ob_hook_58, ob_hook_59, ob_hook_60, ob_hook_61, ob_hook_62, ob_hook_63

// Una linea por segundo mientras el juego esta en VR o se finge: donde se para, si se para.
static void vr_life(uint64_t t)
{
    static const uint8_t k[] = { OB_START, OB_START2D, 63, 60, 61, 62, 59, 48, OB_CAM_OPEN, OB_CAM_FRAME };
    static const char *const nm[] = { " reproyeccion=", " en_2d=", " SubmitFlip=", " GetFlipStatus=", " GetVblankStatus=", " WaitVblank=", " sensores=", " seguimiento=", " camara=", " imagenes_de_camara=" };
    static uint32_t was[sizeof k]; static uint64_t next; static uint32_t lines;
    if (!(hs_faking() || vr_busy()) || md_quiet) { next = 0; return; }
    bool first = !next;
    if (t < next || lines >= 400) return;
    next = t + 1000000;
    if (!first) { mw_line(t); mw_s("VIVO (por segundo) fase="); mw_s(vr_phase()); mw_s(" etapa="); mw_s(et_name()); lines++; }
    for (size_t i = 0; i < sizeof k; i++) {
        uint32_t c = __atomic_load_n(&hs_f[OB_FIRST + k[i]].calls, __ATOMIC_RELAXED);
        if (!first) { mw_s(nm[i]); mw_u(c - was[i]); }
        was[i] = c;
    }
    if (!first) { mw_c('\n'); mw_flush(); }
}

// Cuenta real de imagenes de la TV: primer campo de SceVideoOutVblankStatus (Ghost VR system.c). Solo lectura.
static uint64_t vr_vblank(int32_t port)
{
    hs_fn f = hs_f[OB_FIRST + 61].real;
    if (port < 0 || !f || hs_mod[HS_VIDEO] < 0) return 0;
    uint64_t b[16]; for (int i = 0; i < 16; i++) b[i] = 0;
    return (int32_t)f((uint64_t)(uint32_t)port, (uint64_t)b, 0, 0, 0, 0) < 0 ? 0 : b[0];
}
// Primer aviso: se recuerda cuantas llamadas llevaba cada funcion y se vuelven a anotar las 3 siguientes.
static uint32_t ob_at_mark[OB_N];
static void vr_mark_calls(void)
{
    for (int i = 0; i < OB_N; i++) {
        ob_at_mark[i] = __atomic_load_n(&hs_f[OB_FIRST + i].calls, __ATOMIC_RELAXED);
        __atomic_store_n(&ob_before[i], 0, __ATOMIC_RELAXED);
    }
}
static void vr_calls_summary(void)
{
    if (!vr_mark_at) return;
    mw_s("    llamadas tras el primer aviso:");
    for (int i = 0; i < OB_N; i++) {
        uint32_t c = hs_f[OB_FIRST + i].calls - ob_at_mark[i];
        if (c) { mw_c(' '); mw_s(hs_f[OB_FIRST + i].name); mw_c('='); mw_u(c); }
    }
    mw_c('\n');
}
