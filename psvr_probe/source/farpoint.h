// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// farpoint.h: lo que Farpoint usa y los otros dos juegos no (fp-0.2). Aqui, la tabla; los ganchos, en farpoint_ganchos.h (imagen), farpoint_sonido.h y farpoint_mando.h (arma).
//  - Las dos entregas de imagen propias (Multilayer y WithOverlay) no llegan nunca a la consola, igual que Start. En FP_obs1 solo uso la primera, con una capa.
//  - El sonido 3D pasa a la real con todos sus argumentos y se copia para la Quest.
// Firmas: el programa del juego (argumentos que prepara antes de cada llamada) y shadPS4 audio3d.h y pad.h.
#pragma once
#define FO_FIRST 130
#define FO_N     21
enum { FO_OVER, FO_RESET, FO_LIGHT, FO_INFO, FO_AINIT, FO_AOPEN, FO_ACLOSE, FO_AOUTS, FO_ADEF, FO_POPEN, FO_PCLOSE, FO_PSET, FO_PADV, FO_PPUSH, FO_PFLUSH, FO_BED, FO_ORES, FO_OUNRES, FO_OSET, FO_PCAPS, FO_ATERM };
#define FO_TABLE \
    { "sceHmdReprojectionStartWithOverlay", -1, 4, 0, 0, 0, 0, 0, HS_HMD },    /* (param, postura, flip, segunda capa, opcion) */ \
    { "scePadResetOrientation", -1, 1, 0, 0, 0, 0, 0, HS_PAD }, \
    { "scePadSetLightBar", -1, 2, 0, 0, 0, 0, 0, HS_PAD }, \
    { "scePadGetControllerInformation", -1, 2, 0, 0, 0, 0, 0, HS_PAD }, \
    { "sceAudio3dInitialize", -1, 1, 0, 0, 0, 0, 0, HS_AUDIO3D }, \
    { "sceAudio3dAudioOutOpen", -1, 4, 0, 0, 0, 0, 0, HS_AUDIO3D },            /* 7 argumentos: (puerto, usuario, tipo, indice, muestras, ritmo, formato) */ \
    { "sceAudio3dAudioOutClose", -1, 1, 0, 0, 0, 0, 0, HS_AUDIO3D }, \
    { "sceAudio3dAudioOutOutputs", -1, 2, 0, 0, 0, 0, 0, HS_AUDIO3D },         /* (lista de { puerto, datos }, cuantos) */ \
    { "sceAudio3dGetDefaultOpenParameters", -1, 1, 0, 0, 0, 0, 0, HS_AUDIO3D }, \
    { "sceAudio3dPortOpen", -1, 3, 0, 0, 0, 0, 0, HS_AUDIO3D },                /* (usuario, parametros, puerto*) */ \
    { "sceAudio3dPortClose", -1, 1, 0, 0, 0, 0, 0, HS_AUDIO3D }, \
    { "sceAudio3dPortSetAttribute", -1, 4, 0, 0, 0, 0, 0, HS_AUDIO3D }, \
    { "sceAudio3dPortAdvance", -1, 1, 0, 0, 0, 0, 0, HS_AUDIO3D }, \
    { "sceAudio3dPortPush", -1, 2, 0, 0, 0, 0, 0, HS_AUDIO3D }, \
    { "sceAudio3dPortFlush", -1, 1, 0, 0, 0, 0, 0, HS_AUDIO3D }, \
    { "sceAudio3dBedWrite", -1, 4, 0, 0, 0, 0, 0, HS_AUDIO3D },                /* (puerto, canales, formato, datos, muestras) */ \
    { "sceAudio3dObjectReserve", -1, 2, 0, 0, 0, 0, 0, HS_AUDIO3D }, \
    { "sceAudio3dObjectUnreserve", -1, 2, 0, 0, 0, 0, 0, HS_AUDIO3D }, \
    { "sceAudio3dObjectSetAttributes", -1, 4, 0, 0, 0, 0, 0, HS_AUDIO3D },     /* (puerto, objeto, cuantos, { id, datos*, tamano }*) */ \
    { "sceAudio3dPortGetAttributesSupported", -1, 3, 0, 0, 0, 0, 0, HS_AUDIO3D }, \
    { "sceAudio3dTerminate", -1, 0, 0, 0, 0, 0, 0, HS_AUDIO3D },
