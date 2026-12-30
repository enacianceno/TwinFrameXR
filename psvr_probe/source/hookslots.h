// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// hookslots.h: intercepta llamadas del juego a libSceHmd SIN modificar codigo.
//
// En lugar de reescribir el principio de la funcion (varias escrituras no
// atomicas sobre instrucciones que otro hilo puede estar ejecutando), cambia los
// punteros con los que el juego llama a la libreria:
//  - busca en los datos de eboot.bin valores de 8 bytes alineados e iguales a la
//    direccion real de la funcion (tabla de importaciones, normalmente);
//  - cada uno se cambia con una unica operacion atomica de 8 bytes (CAS). Un hilo
//    que lea a la vez obtiene el puntero antiguo o el nuevo, y ambos funcionan;
//  - la funcion original queda intacta y se llama por su direccion de siempre.
//
// Los ganchos pasan los 6 registros de argumentos y devuelven el registro de
// respuesta completo, sin tocarlos.
//  - La consulta de estado (60 veces/s) solo anota en una cola sin bloqueos.
//  - Las demas (raras) escriben y sincronizan ANTES y DESPUES de cada llamada,
//    para no perder el dato si el juego se cierra dentro.
//
// v1.14: con una ventana de tiempo activa (hs_fake_start), la estructura que
// rellena sceHmdGetDeviceInformation se cambia a "visor listo". El plazo se
// comprueba en cada llamada: caduca aunque el hilo de observacion no corra.
//
// v1.15: tres librerias (hs_f[i].lib): libSceHmd, libSceSysmodule (solo para saber
// cuando se carga la ventana) y libSceHmdSetupDialog (dialog.h).
//
// v1.16: 26 funciones mas que solo se observan (observe.h) e inventario de lo que
// el juego importa. Lo que se finge es exactamente lo mismo que en la v1.15.
//
// v1.17: con la ventana de tiempo activa, sceCameraIsAttached(0) contesta 1 si la real
// contesta 0 (observe.h). La primera llamada a sceHmdOpen, que siempre es la real,
// termina la ficcion. Se observan dos funciones mas de libSceVideoOut.
//
// v1.18: sceHmdOpen sigue siendo la real, pero ya no termina la ficcion. Mientras dure el
// plazo, sceHmdGetDeviceInformationByHandle contesta exito con los mismos datos que
// sceHmdGetDeviceInformation, solo para el identificador que devolvio la real y solo si la
// real da 0x81110003. Se observan 7 funciones mas y se cuentan otras 39 (transparent.h).
//
// v1.19: tambien se contesta a sceHmdGetFieldOfView y sceHmdGet2DEyeOffset (observe.h), con las
// mismas condiciones. Si el juego reabre el visor mas de 20 veces se deja de fingir y se
// guarda lo ultimo que fallo. 25 funciones que solo se contaban ahora se anotan con su respuesta.
//
// v1.20: vrmode.h. El modo de video VR y el inicio de la reproyeccion se contestan sin llamar a la real.
// Esos ganchos no se retiran a los 5 minutos. Se observan ademas 4 funciones de imagen de libSceVideoOut.
//
// v1.22: camhead.h. La camara se finge entera sin llamar a la real y, pasados 20 s sin resultado, tambien una
// cabeza quieta. La ventana ya no se contesta "cancelada" por repetirse.
//
// v1.23: eyecap.h. Camara y cabeza desde el principio, 30 s de VR, dos pares de imagenes y un giro de 20 grados.
// v1.24: medida.h y gnmtap.h. Sin copiar imagenes: ritmo por tramos, coste propio y horas de envio a la GPU.
// Las duraciones se calculan con hs_since: otro hilo puede apuntar una hora posterior a la que ya se habia leido.
//
// Igual que modwatch.h, no llama a la consola directamente.
#pragma once
#include "modwatch.h"

typedef uint64_t (*hs_fn)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);

typedef struct {
    void    *(*symbol)(int32_t module, const char *name, int32_t *err);
    // Tramo de memoria que contiene p; false si no se puede consultar.
    bool     (*range)(uint64_t p, uint64_t *start, uint64_t *end, int32_t *prot);
    int32_t  (*protect)(uint64_t page, size_t size, int32_t prot);
    uint64_t (*now_us)(void);
    void     (*emit_now)(const char *text, size_t len); // desde hilos del juego
    void     (*disk)(const char *text, size_t len);     // v1.24: escribe y sincroniza (md_emit decide cuando)
    void     (*sleep_us)(uint32_t us);
    // v1.23: hora real y archivo de cada par de imagenes
    uint64_t (*unix_us)(void);
    int32_t  (*file_open)(uint32_t pair);
    int32_t  (*file_write)(int32_t fd, const void *p, uint32_t n);   // < 0 = error; escribe todo
    int32_t  (*file_close)(int32_t fd);
    int32_t  (*wake)(uint64_t eq, int32_t id);          // sceKernelTriggerUserEvent
    uint64_t (*gpu_mem)(uint32_t n);                    // memoria a cero legible por la GPU; 0 = no hay
#ifdef AC7
    uint64_t (*self)(void);                             // hilo que llama, y su nombre (32 letras)
    void     (*tname)(char *o);
#endif
} hs_api;

#ifdef CADENA                       // sonido.h
#ifdef AC7
#ifdef FARPOINT
#define HS_NFUNC      151
#else
#define HS_NFUNC      130
#endif
#define EC_FIRST      118
#define ES_FIRST      119
#ifdef FARPOINT
#define HS_NLIB       12
#include "farpoint.h"
#else
#define HS_NLIB       11
#endif
#else
#define HS_NFUNC      118
#define HS_NLIB       10
#endif
#else
#define HS_NFUNC      108
#define HS_NLIB       8
#endif
#define HS_MAX_SLOTS  256
#define HS_RING       1024            // potencia de 2
#define HS_PAGE       0x4000ull
#define HS_LOG_FIRST  8
#define HS_SYNC_MAX   32              // llamadas escritas en el acto por funcion
#define HS_OPEN_FN    2               // sceHmdOpen
#define HS_INFO_FN    3               // sceHmdGetDeviceInformation
#define HS_BYH_FN     4               // sceHmdGetDeviceInformationByHandle
#define HS_CALLERS    8
#define HS_R 1
#define HS_W 2
#define HS_X 4

typedef struct {
    const char *name;
    int         info_arg;     // argumento que apunta a DeviceInformation (-1 = ninguno)
    int         nargs;
    hs_fn volatile real;
    volatile uint32_t calls;
    volatile uint32_t last_sig;
    uint32_t    slots;
    int32_t     err;          // error de sceKernelDlsym
    int         lib;
} hs_func;

typedef struct { uint64_t addr; int fn; bool active; } hs_slot;

typedef struct {
    volatile uint32_t seq;
    int      fn;
    uint32_t n;
    uint64_t t, a[4], ret;
    uint32_t info[8], gap;
    uint64_t from;
    bool     has_info, faked, held;
} hs_event;

enum { HS_HMD, HS_SYSMODULE, HS_DIALOG, HS_CAMERA, HS_TRACKER, HS_VIDEO, HS_USER, HS_GNM, HS_AUDIO, HS_PAD, HS_KERNEL,
#ifdef FARPOINT
    HS_AUDIO3D
#endif
};
static const char *const hs_libname[HS_NLIB] = { "libSceHmd", "libSceSysmodule", "libSceHmdSetupDialog",
    "libSceCamera", "libSceVrTracker", "libSceVideoOut", "libSceUserService", "libSceGnmDriver",
#ifdef CADENA
    "libSceAudioOut", "libScePad",
#ifdef AC7
    "libkernel",
#ifdef FARPOINT
    "libSceAudio3d",
#endif
#endif
#endif
};

// Firmas: shadPS4 264d6b7, src/core/libraries/hmd/hmd.h y hmd.cpp.
static __attribute__((used)) hs_func hs_f[HS_NFUNC] = {
    { "sceHmdInitialize",                  -1, 1, 0, 0, 0, 0, 0, HS_HMD }, // s32 (const InitializeParam*)
    { "sceHmdInitialize315",               -1, 1, 0, 0, 0, 0, 0, HS_HMD }, // s32 (const InitializeParam*)
    { "sceHmdOpen",                        -1, 4, 0, 0, 0, 0, 0, HS_HMD }, // s32 (s32 user, s32 type, s32 index, OpenParam*)
    { "sceHmdGetDeviceInformation",         0, 1, 0, 0, 0, 0, 0, HS_HMD }, // s32 (DeviceInformation*)
    { "sceHmdGetDeviceInformationByHandle", 1, 2, 0, 0, 0, 0, 0, HS_HMD }, // s32 (s32 handle, DeviceInformation*)
    { "sceSysmoduleLoadModule",            -1, 1, 0, 0, 0, 0, 0, HS_SYSMODULE }, // s32 (u16 id)        OpenOrbis Sysmodule.h
    // shadPS4 hmd_setup_dialog.h
    { "sceHmdSetupDialogInitialize",       -1, 0, 0, 0, 0, 0, 0, HS_DIALOG }, // s32 ()
    { "sceHmdSetupDialogOpen",             -1, 1, 0, 0, 0, 0, 0, HS_DIALOG }, // s32 (const Param*)
    { "sceHmdSetupDialogUpdateStatus",     -1, 0, 0, 0, 0, 0, 0, HS_DIALOG }, // Status ()
    { "sceHmdSetupDialogGetStatus",        -1, 0, 0, 0, 0, 0, 0, HS_DIALOG }, // Status ()
    { "sceHmdSetupDialogGetResult",        -1, 1, 0, 0, 0, 0, 0, HS_DIALOG }, // s32 (Result*)
    { "sceHmdSetupDialogClose",            -1, 0, 0, 0, 0, 0, 0, HS_DIALOG }, // s32 ()
    { "sceHmdSetupDialogTerminate",        -1, 0, 0, 0, 0, 0, 0, HS_DIALOG }, // s32 ()
    // Solo observadas (observe.h)
    { "sceCameraIsAttached",                  -1, 1, 0, 0, 0, 0, 0, HS_CAMERA },
    { "sceCameraOpen",                        -1, 4, 0, 0, 0, 0, 0, HS_CAMERA },
    { "sceCameraClose",                       -1, 1, 0, 0, 0, 0, 0, HS_CAMERA },
    { "sceCameraGetDeviceInfo",               -1, 2, 0, 0, 0, 0, 0, HS_CAMERA },
    { "sceCameraGetConfig",                   -1, 2, 0, 0, 0, 0, 0, HS_CAMERA },
    { "sceCameraStart",                       -1, 2, 0, 0, 0, 0, 0, HS_CAMERA },
    { "sceCameraStop",                        -1, 1, 0, 0, 0, 0, 0, HS_CAMERA },
    { "sceVrTrackerQueryMemory",              -1, 2, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerInit",                     -1, 1, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerRegisterDevice",           -1, 2, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerRegisterDevice2",          -1, 2, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerUnregisterDevice",         -1, 1, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerTerm",                     -1, 0, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceHmdClose",                          -1, 1, 0, 0, 0, 0, 0, HS_HMD },
    { "sceHmdTerminate",                      -1, 0, 0, 0, 0, 0, 0, HS_HMD },
    { "sceHmdGetFieldOfView",                 -1, 2, 0, 0, 0, 0, 0, HS_HMD },
    { "sceHmdGet2DEyeOffset",                 -1, 3, 0, 0, 0, 0, 0, HS_HMD },
    { "sceVideoOutOpen",                      -1, 4, 0, 0, 0, 0, 0, HS_VIDEO },
    { "sceVideoOutClose",                     -1, 1, 0, 0, 0, 0, 0, HS_VIDEO },
    { "sceVideoOutGetResolutionStatus",       -1, 2, 0, 0, 0, 0, 0, HS_VIDEO },
    { "sceVideoOutSetFlipRate",               -1, 2, 0, 0, 0, 0, 0, HS_VIDEO },
    { "sceUserServiceGetInitialUser",         -1, 1, 0, 0, 0, 0, 0, HS_USER },
    { "sceUserServiceGetLoginUserIdList",     -1, 1, 0, 0, 0, 0, 0, HS_USER },
    { "sceUserServiceGetEvent",               -1, 1, 0, 0, 0, 0, 0, HS_USER },
    { "sceSysmoduleIsLoaded",                 -1, 1, 0, 0, 0, 0, 0, HS_SYSMODULE },
    { "sceSysmoduleUnloadModule",             -1, 1, 0, 0, 0, 0, 0, HS_SYSMODULE },
    // shadPS4 b485cad, videoout/video_out.cpp, por identificador: kGVLc3htQE8 y N1bEoJ4SRw4
    { "sceVideoOutGetDeviceCapabilityInfo_",  -1, 2, 0, 0, 0, 0, 0, HS_VIDEO }, // s32 (s32 handle, {u64 capability}*)
    { "sceVideoOutConfigureOutputMode_",      -1, 4, 0, 0, 0, 0, 0, HS_VIDEO }, // s32 (s32, u32, const Mode*, const void*, u32, u32)
    // Firma igual en AstroQuest hmd_reprojection.cpp y Ghost VR ps4/agent/hmd.c
    { "sceHmdReprojectionInitialize",         -1, 3, 0, 0, 0, 0, 0, HS_HMD },
    { "sceHmdReprojectionSetDisplayBuffers",  -1, 4, 0, 0, 0, 0, 0, HS_HMD },
#ifdef FARPOINT // farpoint.h
    { "sceHmdReprojectionStartMultilayer",    -1, 4, 0, 0, 0, 0, 0, HS_HMD },
#elif defined AC7      // Ace Combat 7 no enlaza Start: entrega por capas. Ocupa el mismo sitio de la tabla.
    { "sceHmdReprojectionStartMultilayer2",   -1, 4, 0, 0, 0, 0, 0, HS_HMD },
#else
    { "sceHmdReprojectionStart",              -1, 4, 0, 0, 0, 0, 0, HS_HMD },
#endif
    { "sceHmdReprojectionStop",               -1, 0, 0, 0, 0, 0, 0, HS_HMD },
    { "sceHmdReprojectionFinalize",           -1, 0, 0, 0, 0, 0, 0, HS_HMD },
    { "sceHmdReprojectionUnsetDisplayBuffers", -1, 0, 0, 0, 0, 0, 0, HS_HMD },
    { "sceHmdReprojectionSetUserEventStart",  -1, 2, 0, 0, 0, 0, 0, HS_HMD },
    // v1.19: antes solo contadas. Enteros y punteros, 6 argumentos como mucho (shadPS4 y Ghost VR).
    { "sceHmdReprojectionAddDisplayBuffer",                -1, 2, 0, 0, 0, 0, 0, HS_HMD },
    { "sceHmdReprojectionClearUserEventStart",             -1, 0, 0, 0, 0, 0, 0, HS_HMD },
    { "sceHmdReprojectionQueryGarlicBuffAlign",            -1, 0, 0, 0, 0, 0, 0, HS_HMD },
    { "sceHmdReprojectionQueryGarlicBuffSize",             -1, 0, 0, 0, 0, 0, 0, HS_HMD },
    { "sceHmdReprojectionQueryOnionBuffAlign",             -1, 0, 0, 0, 0, 0, 0, HS_HMD },
    { "sceHmdReprojectionQueryOnionBuffSize",              -1, 0, 0, 0, 0, 0, 0, HS_HMD },
    { "sceHmdReprojectionStart2dVr",                       -1, 3, 0, 0, 0, 0, 0, HS_HMD },
    { "sceCameraGetFrameData",                             -1, 2, 0, 0, 0, 0, 0, HS_CAMERA },
    { "sceCameraSetConfig",                                -1, 2, 0, 0, 0, 0, 0, HS_CAMERA },
    { "sceCameraSetVideoSync",                             -1, 2, 0, 0, 0, 0, 0, HS_CAMERA },
    { "sceVideoOutModeSetAny_",                            -1, 2, 0, 0, 0, 0, 0, HS_VIDEO },
    { "sceVrTrackerCpuProcess",                            -1, 1, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerGetPlayAreaWarningInfo",                -1, 1, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerGetResult",                             -1, 2, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerGetTime",                               -1, 1, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerGpuSubmit",                             -1, 1, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerGpuWait",                               -1, 1, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerGpuWaitAndCpuProcess",                  -1, 0, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerNotifyEndOfCpuProcess",                 -1, 1, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerRecalibrate",                           -1, 1, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerRegisterDeviceInternal",                -1, 4, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerResetAll",                              -1, 0, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerResetOrientationRelative",              -1, 2, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerSetDurationUntilStatusNotTracking",     -1, 2, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerUpdateMotionSensorData",                -1, 1, 0, 0, 0, 0, 0, HS_TRACKER },
    // v1.20: ritmo de imagen, siempre reales. OpenOrbis VideoOut.h, shadPS4 video_out.h y Ghost VR system.c.
    { "sceVideoOutGetFlipStatus",                          -1, 2, 0, 0, 0, 0, 0, HS_VIDEO }, // s32 (s32, FlipStatus*)
    { "sceVideoOutGetVblankStatus",                        -1, 2, 0, 0, 0, 0, 0, HS_VIDEO }, // s32 (s32, VblankStatus*)
    { "sceVideoOutWaitVblank",                             -1, 1, 0, 0, 0, 0, 0, HS_VIDEO }, // s32 (s32)
    { "sceVideoOutSubmitFlip",                             -1, 4, 0, 0, 0, 0, 0, HS_VIDEO }, // s32 (s32, s32, u32, s64)
    // Solo contadas (transparent.h). nargs: 1 = etapa buscada, 2 = avance parcial, 0 = no cuenta.
    { "sceHmdReprojectionSetOutputMinColor",               -1, 2, 0, 0, 0, 0, 0, HS_HMD },
    { "sceVideoOutRegisterBuffers",                        -1, 0, 0, 0, 0, 0, 0, HS_VIDEO },
    { "sceVideoOutUnregisterBuffers",                      -1, 0, 0, 0, 0, 0, 0, HS_VIDEO },
    { "sceVideoOutSetBufferAttribute",                     -1, 0, 0, 0, 0, 0, 0, HS_VIDEO },
    { "sceVrTrackerCpuPopMarker",                          -1, 1, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerCpuPushMarker",                         -1, 1, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerGetLiveCaptureId",                      -1, 1, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerSaveInternalBuffers",                   -1, 1, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerSetDeviceRejection",                    -1, 1, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerSetExtendedMode",                       -1, 1, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerSetLEDBrightness",                      -1, 1, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerSetRestingMode",                        -1, 1, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerStartLiveCapture",                      -1, 1, 0, 0, 0, 0, 0, HS_TRACKER },
    { "sceVrTrackerStopLiveCapture",                       -1, 1, 0, 0, 0, 0, 0, HS_TRACKER },
    // v1.24 (gnmtap.h): solo se apunta la hora. Las de copia por DMA, para saber si existen y si el juego las usa.
    { "sceGnmSubmitCommandBuffers", -1, 0, 0, 0, 0, 0, 0, HS_GNM },
    { "sceGnmSubmitCommandBuffersForWorkload", -1, 0, 0, 0, 0, 0, 0, HS_GNM },
    { "sceGnmSubmitAndFlipCommandBuffers", -1, 0, 0, 0, 0, 0, 0, HS_GNM },
    { "sceGnmSubmitAndFlipCommandBuffersForWorkload", -1, 0, 0, 0, 0, 0, 0, HS_GNM },
    { "sceGnmSubmitDone", -1, 0, 0, 0, 0, 0, 0, HS_GNM },
    { "sceGnmRequestFlipAndSubmitDone", -1, 0, 0, 0, 0, 0, 0, HS_GNM },
    { "sceGnmRequestFlipAndSubmitDoneForWorkload", -1, 0, 0, 0, 0, 0, 0, HS_GNM },
    { "sceGnmDingDong", -1, 0, 0, 0, 0, 0, 0, HS_GNM },
    { "sceGnmDingDongForWorkload", -1, 0, 0, 0, 0, 0, 0, HS_GNM },
    { "sceGnmMapComputeQueue", -1, 0, 0, 0, 0, 0, 0, HS_GNM },
    { "sceGnmMapComputeQueueWithPriority", -1, 0, 0, 0, 0, 0, 0, HS_GNM },
    { "sceGnmUnmapComputeQueue", -1, 0, 0, 0, 0, 0, 0, HS_GNM },
    { "sceGnmSdmaOpen", -1, 0, 0, 0, 0, 0, 0, HS_GNM },
    { "sceGnmSdmaCopyLinear", -1, 0, 0, 0, 0, 0, 0, HS_GNM },
    { "sceGnmSdmaCopyTiled", -1, 0, 0, 0, 0, 0, 0, HS_GNM },
    { "sceGnmSdmaCopyWindow", -1, 0, 0, 0, 0, 0, 0, HS_GNM },
    { "sceGnmSdmaFlush", -1, 0, 0, 0, 0, 0, 0, HS_GNM },
#ifdef CADENA
    { "sceAudioOutOpen", -1, 6, 0, 0, 0, 0, 0, HS_AUDIO },
    { "sceAudioOutClose", -1, 1, 0, 0, 0, 0, 0, HS_AUDIO },
    { "sceAudioOutOutput", -1, 2, 0, 0, 0, 0, 0, HS_AUDIO },
    { "sceAudioOutOutputs", -1, 2, 0, 0, 0, 0, 0, HS_AUDIO },
    { "sceAudioOutSetVolume", -1, 3, 0, 0, 0, 0, 0, HS_AUDIO },
    { "sceAudioOutGetPortState", -1, 2, 0, 0, 0, 0, 0, HS_AUDIO },
    { "scePadOpen", -1, 4, 0, 0, 0, 0, 0, HS_PAD },        // s32 (s32 user, s32 type, s32 index, param*)     OpenOrbis Pad.h; mando_ps4.h
    { "scePadRead", -1, 3, 0, 0, 0, 0, 0, HS_PAD },        // s32 (s32 handle, OrbisPadData*, s32 count)
    { "scePadReadState", -1, 2, 0, 0, 0, 0, 0, HS_PAD },   // s32 (s32 handle, OrbisPadData*)
    { "scePadSetVibration", -1, 2, 0, 0, 0, 0, 0, HS_PAD },
#ifdef AC7
    { "sceVideoOutGetEventCount", -1, 1, 0, 0, 0, 0, 0, HS_VIDEO },   // s32 (const suceso*); espera.h
    // espera.h: solo se miden. Firmas: OpenOrbis libkernel.h y shadPS4 video_out.h. Todas con 6 argumentos enteros o menos.
    { "sceKernelWaitEqueue", -1, 5, 0, 0, 0, 0, 0, HS_KERNEL },
    { "sceKernelWaitEventFlag", -1, 5, 0, 0, 0, 0, 0, HS_KERNEL },
    { "sceKernelWaitSema", -1, 3, 0, 0, 0, 0, 0, HS_KERNEL },
    { "scePthreadCondWait", -1, 2, 0, 0, 0, 0, 0, HS_KERNEL },
    { "scePthreadCondTimedwait", -1, 3, 0, 0, 0, 0, 0, HS_KERNEL },
    { "sceKernelUsleep", -1, 1, 0, 0, 0, 0, 0, HS_KERNEL },
    { "pthread_cond_wait", -1, 2, 0, 0, 0, 0, 0, HS_KERNEL },
    { "pthread_cond_timedwait", -1, 3, 0, 0, 0, 0, 0, HS_KERNEL },
    { "sceVideoOutAddFlipEvent", -1, 3, 0, 0, 0, 0, 0, HS_VIDEO },
    { "sceVideoOutAddVblankEvent", -1, 3, 0, 0, 0, 0, 0, HS_VIDEO },
    { "sceVideoOutIsFlipPending", -1, 1, 0, 0, 0, 0, 0, HS_VIDEO },
#ifdef FARPOINT
    FO_TABLE
#endif
#endif
#endif
};
static hs_api   hs;
// Tiempo desde `from`; 0 si es posterior a t. En T2k una resta sin esto dio un numero enorme: avisos sin motivo y corte inmediato.
static uint64_t hs_since(uint64_t t, uint64_t from) { return t > from ? t - from : 0; }
static hs_slot  hs_slots[HS_MAX_SLOTS];
static size_t   hs_nslots;
static hs_event hs_ring[HS_RING];
static volatile uint32_t hs_head, hs_tail, hs_dropped;
static volatile int32_t  hs_inside;     // hilos dentro de un gancho
static int32_t  hs_mod[HS_NLIB] = { -1, -1, -1, -1, -1, -1, -1, -1,
#ifdef CADENA
    -1, -1,
#ifdef AC7
    -1,
#ifdef FARPOINT
    -1,
#endif
#endif
#endif
};
static volatile bool hs_closed;              // ya retirados: no volver a instalar
static uint32_t hs_scans;
static uint64_t hs_scan_bytes, hs_scan_us, hs_next_scan, hs_loaded_us;
static bool     hs_scan_err;
static uint64_t hs_code_base;           // inicio del codigo de eboot.bin

// --- texto en un buffer propio (los hilos del juego no comparten mw_buf) ----
typedef struct { char b[400]; size_t n; } hs_txt;
static void tx_c(hs_txt *x, char c) { if (x->n < sizeof(x->b) - 1) x->b[x->n++] = c; }
static void tx_s(hs_txt *x, const char *s) { while (*s) tx_c(x, *s++); }
static void tx_u(hs_txt *x, uint64_t v)
{
    char t[20]; int n = 0;
    do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n) tx_c(x, t[--n]);
}
static void tx_x(hs_txt *x, uint32_t v)
{
    tx_s(x, "0x");
    for (int sh = 28; sh >= 0; sh -= 4) tx_c(x, "0123456789abcdef"[(v >> sh) & 0xf]);
}
static void tx_t(hs_txt *x, uint64_t us)
{
    uint32_t ms = (uint32_t)((us / 1000) % 1000);
    tx_c(x, '['); tx_u(x, us / 1000000); tx_c(x, '.');
    tx_c(x, (char)('0' + ms / 100)); tx_c(x, (char)('0' + ms / 10 % 10)); tx_c(x, (char)('0' + ms % 10)); tx_s(x, "] ");
}
static void tx_call(hs_txt *x, uint64_t t, const char *what, int fn, uint32_t n, const uint64_t *a)
{
    const hs_func *f = &hs_f[fn];
    tx_t(x, t); tx_s(x, what); tx_c(x, ' '); tx_s(x, f->name); tx_s(x, " #"); tx_u(x, n); tx_c(x, '(');
    for (int k = 0; k < f->nargs; k++) {
        if (k) tx_s(x, ", ");
        bool ptr = k == f->info_arg || (f->info_arg < 0 && k == f->nargs - 1);
        if (ptr) tx_s(x, a[k] ? "puntero" : "NULL"); else tx_x(x, (uint32_t)a[k]);
    }
    tx_c(x, ')');
}
static void tx_info(hs_txt *x, const uint32_t *w)
{
    static const char *st[] = { "LISTO", "NO_LISTO", "NO_DETECTADO", "HMU_DESCONECTADO" };
    tx_s(x, " estado="); tx_u(x, w[0]);
    if (w[0] < 4) { tx_c(x, '('); tx_s(x, st[w[0]]); tx_c(x, ')'); }
    tx_s(x, " usuario="); tx_x(x, w[1]);
    tx_s(x, " panel="); tx_u(x, w[3]); tx_c(x, 'x'); tx_u(x, w[4]);
    tx_s(x, " latencias="); tx_u(x, w[5] & 0xffff); tx_c(x, '/'); tx_u(x, w[5] >> 16);
    tx_s(x, " puesto="); tx_u(x, w[6] & 0xff);
}

// --- respuesta fingida --------------------------------------------------------
// Solo se cambia lo que hs_fake_apply escribe. El resto queda como lo dejo Sony.
static volatile uint64_t hs_fake_until;   // 0 = no fingir
static volatile uint32_t hs_fakes;
static uint64_t hs_fake_from;             // cuando empezo
static volatile bool hs_fake_ever;        // se ha fingido alguna vez en este arranque
static uint32_t hs_fake_user;

static void hs_fake_start(uint64_t until, uint32_t user)
{
    hs_fake_user = user;
    hs_fake_from = hs.now_us();
    hs_fake_ever = true;
    __atomic_store_n(&hs_fake_until, until, __ATOMIC_RELEASE);
}
static void hs_fake_stop(void) { __atomic_store_n(&hs_fake_until, 0, __ATOMIC_RELEASE); }

static void hs_fake_apply(uint32_t *w)
{
    w[0] = 0;                         // estado LISTO                    (shadPS4 hmd.h)
    w[1] = hs_fake_user;              // usuario con sesion iniciada     (AstroQuest)
    w[3] = 1920; w[4] = 1080;         // panel                           (Sony, AstroQuest)
    w[5] = 13000u | (10000u << 16);   // latencia 90/120 Hz, en us       (AstroQuest)
    w[6] = (w[6] & ~0xffu) | 1;       // visor puesto                    (AstroQuest)
}

// --- lado del juego -------------------------------------------------------------
static volatile uint64_t hs_caller[HS_CALLERS];
static volatile uint32_t hs_caller_n[HS_CALLERS];

static void hs_count_caller(uint64_t ra)
{
    for (int i = 0; i < HS_CALLERS; i++) {
        uint64_t v = __atomic_load_n(&hs_caller[i], __ATOMIC_RELAXED);
        if (!v && __atomic_compare_exchange_n(&hs_caller[i], &v, ra, false, __ATOMIC_RELAXED, __ATOMIC_RELAXED)) v = ra;
        if (v == ra) { __atomic_add_fetch(&hs_caller_n[i], 1, __ATOMIC_RELAXED); return; }
    }
}

// Reserva un hueco en la cola; NULL si esta llena.
static volatile uint32_t md_quiet, md_skipped;   // medida.h: tramo con registro minimo
static hs_event *hs_take(uint32_t *at)
{
    if (__atomic_load_n(&md_quiet, __ATOMIC_RELAXED)) { __atomic_add_fetch(&md_skipped, 1, __ATOMIC_RELAXED); return NULL; }
    uint32_t h = __atomic_load_n(&hs_head, __ATOMIC_RELAXED);
    do {
        if (h - __atomic_load_n(&hs_tail, __ATOMIC_ACQUIRE) >= HS_RING) {
            __atomic_add_fetch(&hs_dropped, 1, __ATOMIC_RELAXED);
            return NULL;
        }
    } while (!__atomic_compare_exchange_n(&hs_head, &h, h + 1, true, __ATOMIC_RELAXED, __ATOMIC_RELAXED));
    *at = h;
    return &hs_ring[h % HS_RING];
}

// real = lo que contesto la consola; se anota eso, y aparte si se entrego otra cosa.
static void hs_record(int i, uint32_t n, const uint64_t *a, uint64_t ret, const uint32_t *real, bool faked)
{
    hs_func *f = &hs_f[i];
    uint32_t sig = (uint32_t)ret * 2654435761u + faked;
    if (real) for (int k = 0; k < 8; k++) sig = (sig ^ real[k]) * 16777619u;
    uint32_t prev = __atomic_exchange_n(&f->last_sig, sig, __ATOMIC_RELAXED);
    if (n > HS_LOG_FIRST && sig == prev) return;   // solo las primeras y los cambios

    uint32_t h;
    hs_event *e = hs_take(&h);
    if (!e) return;
    e->fn = i; e->n = n; e->t = hs.now_us(); e->ret = ret; e->faked = faked;
    for (int k = 0; k < 4; k++) e->a[k] = a[k];
    e->has_info = real != NULL;
    if (real) for (int k = 0; k < 8; k++) e->info[k] = real[k];
    __atomic_store_n(&e->seq, h + 1, __ATOMIC_RELEASE);
}

#define HS_ARGS uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6

// v1.19: ultima llamada y ultimo fallo ENTREGADOS al juego mientras se finge, de las funciones
// que interesan (hs_track). Empaquetado: (funcion + 1) << 32 | respuesta. 0 = ninguno.
// Los topes contra un juego que entra en bucle cuentan lo ocurrido en 10 minutos, no en toda la sesion: asi no cortan una partida larga (v1.37).
#define HS_BURST_US 600000000ull
typedef struct { volatile uint64_t from; volatile uint32_t n; } hs_burst;
static uint32_t hs_count(hs_burst *b, uint64_t t)      // apunta uno y devuelve cuantos van en la ventana actual
{
    uint64_t f = __atomic_load_n(&b->from, __ATOMIC_ACQUIRE);
    if ((!f || t > f + HS_BURST_US) && __atomic_compare_exchange_n(&b->from, &f, t, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) __atomic_store_n(&b->n, 0, __ATOMIC_SEQ_CST);
    return __atomic_add_fetch(&b->n, 1, __ATOMIC_SEQ_CST);
}
static hs_burst hs_b_open, hs_b_cam, hs_b_dlg;
#define HS_MAX_REOPEN 40              // v1.22: 40 en total; v1.37: 40 en 10 minutos
static volatile uint64_t hs_last_call, hs_last_fail, hs_before_close, hs_stop_fail, hs_stop_close;
static volatile uint32_t hs_nfail[HS_NFUNC], hs_failcode[HS_NFUNC], hs_nafter[HS_NFUNC];
static volatile uint32_t hs_stopped;      // se dejo de fingir: 1 reaperturas, 2 camara, 3 objetivo logrado, 4 ventanas
static bool hs_faking(void);
static bool hs_track(int i);
static void hs_note(int i, uint64_t r)    // r = lo entregado
{
    if (!hs_track(i) || !hs_faking()) return;
    uint64_t v = (uint64_t)(i + 1) << 32 | (uint32_t)r;
    __atomic_store_n(&hs_last_call, v, __ATOMIC_SEQ_CST);
    if ((int32_t)r >= 0) return;
    __atomic_add_fetch(&hs_nfail[i], 1, __ATOMIC_RELAXED);
    __atomic_store_n(&hs_failcode[i], (uint32_t)r, __ATOMIC_RELAXED);
    __atomic_store_n(&hs_last_fail, v, __ATOMIC_SEQ_CST);
}
static void tx_pack(hs_txt *x, uint64_t v)
{
    if (!v) { tx_s(x, "ninguno"); return; }
    tx_s(x, hs_f[(v >> 32) - 1].name); tx_s(x, " -> "); tx_x(x, (uint32_t)v);
}

// Consulta de estado del visor.
static uint64_t md_tsc(void); static void md_cost(uint64_t from, uint64_t real);
static __attribute__((noinline)) uint64_t hs_hook_info(HS_ARGS)
{
    uint64_t k0 = md_tsc();
    __atomic_add_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL);
    hs_count_caller((uint64_t)__builtin_return_address(0));
    uint64_t k1 = md_tsc(), r = hs_f[HS_INFO_FN].real(a1, a2, a3, a4, a5, a6), kr = md_tsc() - k1;
    uint32_t n = __atomic_add_fetch(&hs_f[HS_INFO_FN].calls, 1, __ATOMIC_RELAXED);
    uint64_t a[4] = { a1, a2, a3, a4 };
    // La funcion acaba de rellenar la estructura con exito: es legible y escribible.
    uint32_t *w = (int32_t)r >= 0 ? (uint32_t *)a1 : NULL, real[8];
    bool faked = false;
    if (w) {
        for (int k = 0; k < 8; k++) real[k] = w[k];
        uint64_t until = __atomic_load_n(&hs_fake_until, __ATOMIC_ACQUIRE);
        if (until && real[0] != 0 && hs.now_us() < until) {
            hs_fake_apply(w);
            faked = true;
            if (__atomic_add_fetch(&hs_fakes, 1, __ATOMIC_RELAXED) == 1) {
                hs_txt x; x.n = 0;
                tx_t(&x, hs.now_us()); tx_s(&x, "PRIMERA RESPUESTA FINGIDA:"); tx_info(&x, w); tx_c(&x, '\n');
                hs.emit_now(x.b, x.n);
            }
        }
    }
    hs_record(HS_INFO_FN, n, a, r, w ? real : NULL, faked);
    md_cost(k0, kr);
    __atomic_sub_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL);
    return r;
}

// Resto de funciones de libSceHmd (sceHmdOpen incluida): nunca se cambia nada. Se escribe antes y despues.
static uint64_t hs_pass(int i, HS_ARGS)
{
    __atomic_add_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL);
    uint32_t n = __atomic_add_fetch(&hs_f[i].calls, 1, __ATOMIC_RELAXED);
    uint64_t a[4] = { a1, a2, a3, a4 };
    bool sync = n <= HS_SYNC_MAX;
    if (sync) {
        hs_txt x; x.n = 0;
        tx_call(&x, hs.now_us(), "ENTRA", i, n, a); tx_c(&x, '\n');
        hs.emit_now(x.b, x.n);
    }
    uint64_t r = hs_f[i].real(a1, a2, a3, a4, a5, a6);
    const uint32_t *w = hs_f[i].info_arg >= 0 && (int32_t)r >= 0 ? (const uint32_t *)a[hs_f[i].info_arg] : NULL;
    if (sync) {
        hs_txt x; x.n = 0;
        tx_call(&x, hs.now_us(), "SALE ", i, n, a); tx_s(&x, " -> "); tx_x(&x, (uint32_t)r);
        if (w) tx_info(&x, w);
        tx_c(&x, '\n');
        hs.emit_now(x.b, x.n);
    } else hs_record(i, n, a, r, w, false);
    hs_note(i, r);
    __atomic_sub_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL);
    return r;
}
#define HS_DEF(i) static __attribute__((noinline)) uint64_t hs_hook_##i(HS_ARGS) { return hs_pass(i, a1, a2, a3, a4, a5, a6); }
HS_DEF(0) HS_DEF(1) HS_DEF(6)

// sceHmdOpen: siempre la real, escrita en disco antes y despues. Si llega mientras se
// finge, se guarda el identificador que devolvio para contestar a la consulta siguiente.
static volatile uint32_t hs_open_faking;  // llamadas recibidas mientras se fingia
static volatile int32_t  hs_handle = -1;  // identificador vigente de la real (-1 = ninguno)
static volatile uint32_t hs_byh_fakes;    // consultas por identificador contestadas con exito
static volatile uint32_t hs_stage;        // despues de lo anterior: seguimiento, modo de video o reproyeccion
static volatile uint32_t hs_part;         // despues de lo anterior: otros pasos (avance parcial)
static volatile uint32_t hs_closes;       // cierres del visor despues de lo anterior
static void tr_mark(void);
static bool hs_faking(void)
{
    uint64_t until = __atomic_load_n(&hs_fake_until, __ATOMIC_ACQUIRE);
    return until && hs.now_us() < until;
}
static __attribute__((noinline)) uint64_t hs_hook_2(HS_ARGS)
{
    bool in = hs_faking();
    if (in) __atomic_add_fetch(&hs_open_faking, 1, __ATOMIC_SEQ_CST);
    uint32_t k = in ? hs_count(&hs_b_open, hs.now_us()) : 0;
    uint32_t no = 0;
    if (k > HS_MAX_REOPEN + 1 && __atomic_compare_exchange_n(&hs_stopped, &no, 1, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) {
        hs_stop_fail = hs_last_fail; hs_stop_close = hs_before_close;
        hs_fake_stop();
        hs_txt x; x.n = 0;
        tx_t(&x, hs.now_us()); tx_s(&x, "TOPE: el juego ha reabierto el visor "); tx_u(&x, k - 1);
        tx_s(&x, " veces; se deja de fingir. Ultimo fallo: "); tx_pack(&x, hs_stop_fail);
        tx_s(&x, ". Ultima llamada antes de cerrar: "); tx_pack(&x, hs_stop_close); tx_c(&x, '\n');
        hs.emit_now(x.b, x.n);
    }
    in = in && !__atomic_load_n(&hs_stopped, __ATOMIC_SEQ_CST);
    uint64_t r = hs_pass(HS_OPEN_FN, a1, a2, a3, a4, a5, a6);
    if (in) {
        if ((int32_t)r >= 0) __atomic_store_n(&hs_handle, (int32_t)r, __ATOMIC_SEQ_CST);
        hs_txt x; x.n = 0;
        tx_t(&x, hs.now_us()); tx_s(&x, "sceHmdOpen llamada mientras se fingia: respuesta REAL "); tx_x(&x, (uint32_t)r);
        tx_s(&x, (int32_t)r >= 0 ? "; se sigue fingiendo hasta que venza el plazo\n" : "; sin identificador: la consulta por identificador no se fingira\n");
        hs.emit_now(x.b, x.n);
    }
    return r;
}

// Consulta por identificador. Error que da la real sin visor (visto en T2g; shadPS4 y
// AstroQuest hmd.cpp: ORBIS_HMD_ERROR_HANDLE_INVALID). Cualquier otro error pasa intacto.
#define HS_E_HANDLE 0x81110003u
static bool hs_can_write(uint64_t p, uint32_t n);
static __attribute__((noinline)) uint64_t hs_hook_4(HS_ARGS)
{
    __atomic_add_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL);
    uint32_t n = __atomic_add_fetch(&hs_f[HS_BYH_FN].calls, 1, __ATOMIC_RELAXED);
    uint64_t a[4] = { a1, a2, a3, a4 };
    bool sync = n <= HS_SYNC_MAX;
    hs_txt x;
    if (sync) { x.n = 0; tx_call(&x, hs.now_us(), "ENTRA", HS_BYH_FN, n, a); tx_c(&x, '\n'); hs.emit_now(x.b, x.n); }
    uint64_t r = hs_f[HS_BYH_FN].real(a1, a2, a3, a4, a5, a6);
    uint32_t *w = (uint32_t *)a2, real[8];
    bool ok = (int32_t)r >= 0 && w, fake = false;
    if (ok) for (int k = 0; k < 8; k++) real[k] = w[k];
    int32_t h = __atomic_load_n(&hs_handle, __ATOMIC_SEQ_CST);
    if (w && h >= 0 && (int32_t)a1 == h && hs_faking()) {
        if (ok) fake = real[0] != 0;
        else if ((uint32_t)r == HS_E_HANDLE) {   // la real no ha escrito nada: comprobar antes el destino
            fake = hs_can_write(a2, 32);
        }
    }
    if (fake) {
        if (!ok) for (int k = 0; k < 8; k++) w[k] = 0;   // como hace la funcion al contestar con exito (shadPS4)
        hs_fake_apply(w);
        if (__atomic_add_fetch(&hs_byh_fakes, 1, __ATOMIC_SEQ_CST) == 1) tr_mark();
    }
    if (sync) {
        x.n = 0; tx_call(&x, hs.now_us(), "SALE ", HS_BYH_FN, n, a); tx_s(&x, " -> "); tx_x(&x, (uint32_t)r);
        if (ok) tx_info(&x, real);
        if (fake) { tx_s(&x, " REAL | ENTREGADO: 0x00000000"); tx_info(&x, w); tx_s(&x, " (fingido)"); }
        tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
    } else hs_record(HS_BYH_FN, n, a, r, ok ? real : NULL, fake);
    hs_note(HS_BYH_FN, fake ? 0 : r);
    __atomic_sub_fetch(&hs_inside, 1, __ATOMIC_ACQ_REL);
    return fake ? 0 : r;
}
// Destino comprobado antes de escribir: legible, escribible y con sitio para n bytes.
static bool hs_can_write(uint64_t p, uint32_t n)
{
    uint64_t s, e; int32_t prot;
    return p && hs.range(p, &s, &e, &prot) && (prot & HS_R) && (prot & HS_W) && p + n <= e;
}
#include "vrmode.h"
#include "medida.h"
#include "cadena.h"
#include "camhead.h"
#ifdef AC7
#include "espera.h"
#include "cargando.h"
#endif
#include "observe.h"
#ifdef FARPOINT
#include "farpoint_ganchos.h"
#else
#define FO_HOOKS
#define FO_N 0
#endif
#include "dialog.h"
#include "transparent.h"
#if defined AC7 && defined PARTIDA && !defined FARPOINT
#include "tv.h"
#endif
#include "gnmtap.h"
#if defined AC7 && defined PARTIDA && !defined FARPOINT
// sceVideoOutUnregisterBuffers (la 2 de transparent.h): primero se deja de leer; despues, lo de siempre. Guarda todos los registros, como los de gnmtap.h.
#define TV_GONE_K 2
static __attribute__((naked, used)) uint64_t tv_hook_gone(HS_ARGS) { __asm__(
    "pushq %%rax\n\t" "pushq %%r9\n\t" "pushq %%r8\n\t" "pushq %%rcx\n\t" "pushq %%rdx\n\t" "pushq %%rsi\n\t" "pushq %%rdi\n\t" "pushq %%r10\n\t" "pushq %%rbp\n\t"
    "movq %%rsp, %%rbp\n\t" "subq $256, %%rsp\n\t" "andq $-16, %%rsp\n\t" GN_X(GN_SAVE)
    "cld\n\t" "callq tv_gone\n\t" GN_X(GN_LOAD)
    "movq %%rbp, %%rsp\n\t" "popq %%rbp\n\t" "popq %%r10\n\t" "popq %%rdi\n\t" "popq %%rsi\n\t" "popq %%rdx\n\t" "popq %%rcx\n\t" "popq %%r8\n\t" "popq %%r9\n\t" "popq %%rax\n\t"
    "jmp tr_hook_2" : : : ); }
#undef TR_HOOKS
#define TR_HOOKS tr_hook_0, tr_hook_1, tv_hook_gone, tr_hook_3, tr_hook_4, tr_hook_5, tr_hook_6, tr_hook_7, tr_hook_8, tr_hook_9, tr_hook_10, tr_hook_11, tr_hook_12, tr_hook_13
#endif
#include "gpujob.h"
#ifdef CADENA
#include "sonido.h"
#ifdef FARPOINT
#include "farpoint_sonido.h"
#endif
#include "gpulec.h"
#include "mando_ps4.h"
#else
#define PM_HOOKS
static bool pm_take(const cad_pad_pkt *p, uint32_t ip, uint64_t t) { (void)p; (void)ip; (void)t; return false; }
static void gl_turn(uint64_t t) { (void)t; }
static __attribute__((unused)) uint32_t gl_gate(uint32_t l, uint64_t a, uint64_t b, uint32_t pitch, uint32_t w, uint32_t h, uint32_t w3) { (void)a; (void)b; (void)pitch; (void)w; (void)h; (void)w3; return l; }
static __attribute__((unused)) void gl_note(uint64_t t) { (void)t; }
static bool gl_start(cad_slot *s, uint64_t t, uint64_t a, uint64_t b, uint32_t w3) { (void)s; (void)t; (void)a; (void)b; (void)w3; return false; }
static bool gl_work(void) { return false; }
static bool gl_ready(void) { return false; }
static void gl_summary(void) { }
static __attribute__((unused)) void gl_tick(uint64_t t) { (void)t; }
#define PM_N 0
static void pm_summary(void) { }
#define SN_HOOKS
#define SN_N 0
static void sn_summary(void) { }
#endif
#ifdef AC7
#define EC_HOOKS , ec_hook ES_HOOKS
#define EC_N (1 + ES_N)
#else
#define EC_HOOKS
#define EC_N 0
#endif
static const hs_fn hs_hooks[HS_NFUNC] = { hs_hook_0, hs_hook_1, hs_hook_2, hs_hook_info, hs_hook_4, sm_hook_load,
    hs_hook_6, dl_hook_open, dl_hook_update, dl_hook_getstatus, dl_hook_result, dl_hook_close, dl_hook_term,
    OB_HOOKS, TR_HOOKS, GN_HOOKS SN_HOOKS PM_HOOKS EC_HOOKS FO_HOOKS };
_Static_assert(OB_FIRST + OB_N == TR_FIRST && TR_FIRST + TR_N == GN_FIRST && GN_FIRST + GN_N + SN_N + PM_N + EC_N + FO_N == HS_NFUNC, "tabla");

// --- lado del hilo de observacion --------------------------------------------
// Cambia un puntero con CAS. 0 = hecho; 1 = ya no valia `from`; <0 = error.
static int32_t hs_swap(uint64_t addr, uint64_t from, uint64_t to)
{
    uint64_t s, e; int32_t prot;
    if (!hs.range(addr, &s, &e, &prot) || !(prot & HS_R)) return -1;
    uint64_t page = addr & ~(HS_PAGE - 1);
    bool ro = !(prot & HS_W);
    if (ro) {   // la pagina sigue siendo legible en todo momento
        int32_t r = hs.protect(page, HS_PAGE, prot | HS_W);
        if (r < 0) return r;
    }
    uint64_t expect = from;
    bool ok = __atomic_compare_exchange_n((uint64_t *)addr, &expect, to, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    if (ro) hs.protect(page, HS_PAGE, prot);
    return ok ? 0 : 1;
}

static void hs_found(uint64_t t, int i, uint64_t addr)
{
    size_t k = 0;
    while (k < hs_nslots && hs_slots[k].addr != addr) k++;
    if (k == HS_MAX_SLOTS) {
        if (!hs_scan_err) { mw_line(t); mw_s("ERROR demasiadas referencias; el resto no se toca\n"); hs_scan_err = true; }
        return;
    }
    int32_t r = hs_swap(addr, (uint64_t)hs_f[i].real, (uint64_t)hs_hooks[i]);
    if (r != 0) {
        if (!hs_scan_err) {
            mw_line(t); mw_s("ERROR al interceptar "); mw_s(hs_f[i].name); mw_s(" -> "); mw_x((uint32_t)r); mw_c('\n');
            hs_scan_err = true;
        }
        return;
    }
    if (k == hs_nslots) hs_nslots++;
    hs_slots[k].addr = addr; hs_slots[k].fn = i; hs_slots[k].active = true;
    hs_f[i].slots++;
    mw_line(t); mw_s("GANCHO "); mw_s(hs_f[i].name); mw_s(" (puntero en ");
    mw_x((uint32_t)(addr >> 32)); mw_c(':'); mw_x((uint32_t)addr); mw_s(")\n");
}

// Recorre [start, end) y cambia los punteros a las funciones buscadas.
static void hs_scan(uint64_t start, uint64_t end)
{
    // Filtro previo: las librerias estan juntas y lejos de los datos del juego.
    uint64_t t = hs.now_us(), lo = ~0ull, hi = 0;
    for (int i = 0; i < HS_NFUNC; i++) {
        uint64_t v = hs_mod[hs_f[i].lib] >= 0 ? (uint64_t)hs_f[i].real : 0;
        if (v) { if (v < lo) lo = v; if (v > hi) hi = v; }
    }
    if (!hi) return;
    uint64_t p = (start + 7) & ~7ull;
    while (p + 8 <= end) {
        uint64_t s, e; int32_t prot;
        if (!hs.range(p, &s, &e, &prot) || e <= p) {
            if (!hs_scan_err) { mw_line(t); mw_s("ERROR no se pudo consultar la memoria de eboot.bin; busqueda incompleta\n"); hs_scan_err = true; }
            return;
        }
        if (e > end) e = end;
        if ((prot & HS_R) && !(prot & HS_X)) {   // solo datos, nunca codigo
            for (uint64_t q = p; q + 8 <= e; q += 8) {
                uint64_t v = *(volatile uint64_t *)q;
                if (v - lo > hi - lo) continue;
                for (int i = 0; i < HS_NFUNC; i++)
                    if (v && hs_mod[hs_f[i].lib] >= 0 && v == (uint64_t)hs_f[i].real) { hs_found(t, i, q); break; }
            }
            hs_scan_bytes += e - p;
        }
        p = e;
    }
}

// Escribe los eventos pendientes.
static void hs_drain(void)
{
    tr_drain();
    uint32_t tail = hs_tail;
    for (;;) {
        hs_event *e = &hs_ring[tail % HS_RING];
        if (__atomic_load_n(&e->seq, __ATOMIC_ACQUIRE) != tail + 1) break;
        hs_txt x; x.n = 0;
        if (e->fn >= OB_FIRST) tx_ob(&x, e); else {
        tx_call(&x, e->t, "LLAMADA", e->fn, e->n, e->a); tx_s(&x, " -> "); tx_x(&x, (uint32_t)e->ret);
        if (e->has_info) { if (e->faked) tx_s(&x, " REAL:"); tx_info(&x, e->info); }
        if (e->faked) tx_s(&x, " | ENTREGADO: visor LISTO (fingido)");
        tx_c(&x, '\n'); }
        x.b[x.n] = 0; mw_s(x.b);
        tail++;
        __atomic_store_n(&hs_tail, tail, __ATOMIC_RELEASE);
    }
    mw_flush();
}

// Reacciona a la carga o descarga de una libreria. module < 0 = no cargada.
static void hs_update_lib(int lib, int32_t module)
{
    if (hs_closed || module == hs_mod[lib]) return;
    // La lista puede mostrar una libreria a medio cargar o descargar (visto en T2e):
    // si falta algun simbolo se vuelve a probar en la vuelta siguiente, 5 veces.
    static int retry[HS_NLIB];
    if (module >= 0 && retry[lib] < 5)
        for (int i = 0; i < HS_NFUNC; i++) {
            int32_t e = 0;
            if (hs_f[i].lib == lib && !hs.symbol(module, hs_f[i].name, &e)) { retry[lib]++; return; }
        }
    retry[lib] = 0;
    uint64_t t = hs.now_us();
    hs_mod[lib] = module;
    hs_next_scan = 0;
    hs_loaded_us = t;
    if (module < 0) { mw_line(t); mw_s(hs_libname[lib]); mw_s(" descargada: se deja de buscar\n"); mw_flush(); return; }
    for (int i = 0; i < HS_NFUNC; i++) {
        if (hs_f[i].lib != lib) continue;
        int32_t err = 0;
        void *p = hs.symbol(module, hs_f[i].name, &err);
        hs_f[i].err = p ? 0 : (err ? err : -1);
        if (p) __atomic_store_n((uint64_t *)&hs_f[i].real, (uint64_t)p, __ATOMIC_SEQ_CST);
        mw_line(t); mw_s(hs_f[i].name);
        if (p) mw_s(": localizada\n"); else { mw_s(": ERROR al localizarla -> "); mw_x((uint32_t)hs_f[i].err); mw_c('\n'); }
    }
    mw_flush();
}

// Peticion del hilo del juego que acaba de cargar la ventana. Uso: rq = hs_request();
// releer modulos si rq; hs_update_lib(); hs_tick(); hs_done(rq).
static uint32_t hs_request(void)
{
    uint32_t q = __atomic_load_n(&hs_req, __ATOMIC_SEQ_CST);
    if (q == __atomic_load_n(&hs_ack, __ATOMIC_SEQ_CST)) return 0;
    hs_next_scan = 0;
    return q;
}
static void hs_done(uint32_t q) { if (q) __atomic_store_n(&hs_ack, q, __ATOMIC_SEQ_CST); }

// Busca referencias nuevas: ~5 % de un nucleo los 10 primeros segundos y luego
// una vez cada 5 s (en T2c se buscaba todo el rato sin encontrar nada mas).
static void hs_tick(const uint64_t (*seg)[2], size_t nseg)
{
    uint64_t t = hs.now_us();
    if (!hs_closed && !md_quiet && hs_mod[HS_HMD] + hs_mod[HS_SYSMODULE] + hs_mod[HS_DIALOG] + hs_mod[HS_TRACKER] > -4 && t >= hs_next_scan) {
        for (size_t i = 0; i < nseg; i++) hs_scan(seg[i][0], seg[i][1]);
        uint64_t took = hs.now_us() - t, wait = took * 20;
        hs_scans++; hs_scan_us += took;
        uint64_t min = t - hs_loaded_us > 10000000 ? 5000000 : 100000;
        hs_next_scan = t + took + (wait < min ? min : wait);
        mw_flush();
    }
    hs_drain();
}

// Devuelve los punteros originales. Si queda una ventana fingida sin cerrar, sus
// funciones siguen interceptadas para que el juego pueda terminarla (salvo force,
// al descargar el plugin): la real no sabe nada de esa ventana. Los hilos que esten dentro terminan solos.
static void hs_remove(bool force)
{
    hs_fake_stop();
    if (hs_closed) return;
    hs_closed = true;
    size_t ok = 0, other = 0, kept = 0, vr = 0;
    bool keep = !force && __atomic_load_n(&dl_ses, __ATOMIC_SEQ_CST) != DL_NONE;
    for (size_t k = 0; k < hs_nslots; k++) {
        if (!hs_slots[k].active) continue;
        int i = hs_slots[k].fn;
        if (keep && hs_f[i].lib == HS_DIALOG) { kept++; continue; }
#ifdef FARPOINT
        if (!force && hs_fake_ever && i == FO_FIRST + FO_OVER) { vr++; continue; }      // tampoco esta puede llegar a la consola
#endif
        if (!force && hs_fake_ever && ob_keep(i)) { vr++; continue; }   // el modo VR sigue retenido hasta cerrar el juego
        // Si la libreria ya no esta, su direccion no vale: no se escribe nada.
        if (hs_mod[hs_f[i].lib] >= 0 && hs_swap(hs_slots[k].addr, (uint64_t)hs_hooks[i], (uint64_t)hs_f[i].real) == 0) ok++; else other++;
        hs_slots[k].active = false;
    }
    hs_drain();
    mw_line(hs.now_us()); mw_s("GANCHOS RETIRADOS: "); mw_u(ok); mw_s(" punteros restaurados, "); mw_u(other); mw_s(" sin restaurar");
    if (kept) { mw_s(", "); mw_u(kept); mw_s(" siguen puestos (ventana fingida sin cerrar)"); }
    if (vr) { mw_s(", "); mw_u(vr); mw_s(" siguen puestos (video VR, reproyeccion y camara)"); }
    mw_c('\n');
    mw_flush();
}

static void hs_summary(void)
{
    for (int i = 0; i < HS_NFUNC; i++) {
        const hs_func *f = &hs_f[i];
        mw_s("    "); mw_s(f->name); mw_s(": ");
        if (f->err) { mw_s("ERROR, no localizada -> "); mw_x((uint32_t)f->err); }
        else if (!f->real) mw_s("sin datos (su libreria no estaba cargada)");
        else if (!f->slots) mw_s("SIN REFERENCIA en eboot.bin: no se sabe si se llama");
        else { mw_u(f->calls); mw_s(" llamadas observadas, "); mw_u(f->slots); mw_s(" punteros"); if (i >= OB_FIRST && i < TR_FIRST) { mw_s(", en huecos="); mw_u(ob_gap_calls[i - OB_FIRST]); } }
        mw_c('\n');
    }
    mw_s("    respuestas_fingidas="); mw_u(hs_fakes); mw_s(" ventanas_fingidas="); mw_u(dl_count); mw_s("; consultas por origen:");
    for (int i = 0; i < HS_CALLERS && hs_caller[i]; i++) {
        mw_c(' '); mw_x((uint32_t)(hs_caller[i] - hs_code_base)); mw_c('='); mw_u(hs_caller_n[i]);
    }
    mw_c('\n');
    mw_s("    camara_fingida="); mw_u(ob_cam_fakes); mw_s(" en_huecos_distintos="); mw_u(ob_cam_gaps);
    mw_s(" sceHmdOpen_mientras_se_fingia="); mw_u(hs_open_faking);
    mw_c('\n');
    mw_s("    por_identificador_fingidas="); mw_u(hs_byh_fakes); mw_s(" campo_de_vision_fingidas="); mw_u(ob_fov_fakes);
    mw_s(" ojos_fingidas="); mw_u(ob_eye_fakes); mw_s(" cierres_del_visor="); mw_u(hs_closes);
    mw_s(" parado_por_tope="); mw_s(hs_stopped && hs_stopped != 3 ? "SI" : "NO"); mw_c('\n');
    hs_txt x; x.n = 0;
    tx_s(&x, "    ultimo_fallo="); tx_pack(&x, hs_stopped == 1 ? hs_stop_fail : hs_last_fail);
    tx_s(&x, "; antes_de_cerrar="); tx_pack(&x, hs_stopped == 1 ? hs_stop_close : hs_before_close); tx_c(&x, '\n');
    x.b[x.n] = 0; mw_s(x.b);
    for (int i = 0; i < HS_NFUNC; i++) {
        if (hs_nafter[i]) { mw_s("    ALCANZADA "); mw_s(hs_f[i].name); mw_s(" veces="); mw_u(hs_nafter[i]); mw_c('\n'); }
        if (hs_nfail[i]) { mw_s("    FALLO "); mw_s(hs_f[i].name); mw_s(" veces="); mw_u(hs_nfail[i]); mw_s(" ultimo="); mw_x(hs_failcode[i]); mw_c('\n'); }
    }
    // EXITO solo con seguimiento, modo de video o reproyeccion. paso_nuevo = algo que no se vio en T2h.
    mw_s("    etapa_buscada="); mw_u(hs_stage); mw_s(" otros_pasos="); mw_u(hs_part);
    mw_s(" paso_nuevo="); mw_s(hs_stage || hs_part ? "SI" : "NO");
    mw_s(" criterio_T2i="); mw_s(!hs_fake_ever ? "SIN_FINGIR" : !hs_byh_fakes ? "NO_VALIDA" : hs_stage ? "EXITO" : "AVANCE_PARCIAL"); mw_c('\n');
    et_summary();
    md_summary();
#ifdef FARPOINT
    fo_summary();
#endif
    gn_summary();
    vr_summary();
    mw_s("    busquedas="); mw_u(hs_scans); mw_s(" MB_leidos="); mw_u(hs_scan_bytes >> 20);
    mw_s(" ms_buscando="); mw_u(hs_scan_us / 1000); mw_s(" eventos_perdidos="); mw_u(hs_dropped);
    mw_s(hs_scan_err ? " CON ERRORES DE BUSQUEDA\n" : "\n");
    mw_flush();
}

// --- ritmo de consultas ----------------------------------------------------------
static uint64_t hs_rate_t;
static uint32_t hs_rate_n, hs_rate_logged = 0xffffffff;

// Una vez por segundo: consultas/s, o -1 si aun no toca. Escribe solo si cambia
// mas de un 20 % (y mas de 6/s) respecto a lo ultimo escrito.
static int32_t hs_rate_tick(void)
{
    uint64_t t = hs.now_us();
    uint32_t n = __atomic_load_n(&hs_f[HS_INFO_FN].calls, __ATOMIC_RELAXED);
    if (!hs_rate_t) { hs_rate_t = t; hs_rate_n = n; return -1; }
    uint64_t dt = t - hs_rate_t;
    if (dt < 1000000) return -1;
    uint32_t v = (uint32_t)(((uint64_t)(n - hs_rate_n) * 1000000 + dt / 2) / dt);
    hs_rate_t = t; hs_rate_n = n;
    uint32_t last = hs_rate_logged, diff = v > last ? v - last : last - v;
    if (last == 0xffffffff || (diff > 6 && diff > last / 5)) {
        mw_line(t); mw_s("RITMO "); mw_u(v); mw_s(" consultas/s\n"); mw_flush();
        hs_rate_logged = v;
    }
    return (int32_t)v;
}

#include "inventory.h"
