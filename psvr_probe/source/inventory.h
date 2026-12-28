// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// inventory.h: que funciones de estas librerias importa el juego (v1.16).
// Solo lee los datos de eboot.bin; no intercepta nada. Sirve para las funciones cuya
// firma no esta respaldada. Que se importe no demuestra que se llame.
// Nombres: cabeceras de shadPS4 (Hmd, VrTracker, Camera) y OpenOrbis (VideoOut, UserService).
#pragma once
#ifdef AC7
#define INV_N 324
#else
#define INV_N 328
#endif
static const struct { const char *name; int lib; } inv_f[INV_N] = {
    { "sceHmdDistortionGet2dVrCommand", HS_HMD },
    { "sceHmdDistortionGetCompoundEyeCorrectionCommand", HS_HMD },
    { "sceHmdDistortionGetCorrectionCommand", HS_HMD },
    { "sceHmdDistortionGetWideNearCorrectionCommand", HS_HMD },
    { "sceHmdDistortionGetWorkMemoryAlign", HS_HMD },
    { "sceHmdDistortionGetWorkMemorySize", HS_HMD },
    { "sceHmdDistortionInitialize", HS_HMD },
    { "sceHmdDistortionSetOutputMinColor", HS_HMD },
    { "sceHmdDistortionTerminate", HS_HMD },
    { "sceHmdGetAssyError", HS_HMD },
    { "sceHmdGetDistortionParams", HS_HMD },
    { "sceHmdGetInertialSensorData", HS_HMD },
    { "sceHmdReprojectionClearUserEventEnd", HS_HMD },
    { "sceHmdReprojectionDebugGetLastInfo", HS_HMD },
    { "sceHmdReprojectionDebugGetLastInfoMultilayer", HS_HMD },
    { "sceHmdReprojectionFinalizeCapture", HS_HMD },
    { "sceHmdReprojectionInitializeCapture", HS_HMD },
    { "sceHmdReprojectionSetCallback", HS_HMD },
    { "sceHmdReprojectionSetUserEventEnd", HS_HMD },
    { "sceHmdReprojectionStartCapture", HS_HMD },
    { "sceHmdReprojectionStartLiveCapture", HS_HMD },
    { "sceHmdReprojectionStartMultilayer", HS_HMD },
    { "sceHmdReprojectionStartMultilayer2", HS_HMD },
    { "sceHmdReprojectionStartWideNear", HS_HMD },
    { "sceHmdReprojectionStartWideNearWithOverlay", HS_HMD },
    { "sceHmdReprojectionStartWithOverlay", HS_HMD },
    { "sceHmdReprojectionStopCapture", HS_HMD },
    { "sceHmdReprojectionStopLiveCapture", HS_HMD },
    { "sceHmdReprojectionUnsetCallback", HS_HMD },
    { "sceCameraAccGetData", HS_CAMERA },
    { "sceCameraAudioClose", HS_CAMERA },
    { "sceCameraAudioGetData", HS_CAMERA },
    { "sceCameraAudioGetData2", HS_CAMERA },
    { "sceCameraAudioOpen", HS_CAMERA },
    { "sceCameraAudioReset", HS_CAMERA },
    { "sceCameraChangeAppModuleState", HS_CAMERA },
    { "sceCameraCloseByHandle", HS_CAMERA },
    { "sceCameraDeviceOpen", HS_CAMERA },
    { "sceCameraGetAttribute", HS_CAMERA },
    { "sceCameraGetAutoExposureGain", HS_CAMERA },
    { "sceCameraGetAutoWhiteBalance", HS_CAMERA },
    { "sceCameraGetCalibData", HS_CAMERA },
    { "sceCameraGetCalibDataFromDevice", HS_CAMERA },
    { "sceCameraGetCalibrationData", HS_CAMERA },
    { "sceCameraGetContrast", HS_CAMERA },
    { "sceCameraGetDefectivePixelCancellation", HS_CAMERA },
    { "sceCameraGetDeviceConfig", HS_CAMERA },
    { "sceCameraGetDeviceConfigWithoutHandle", HS_CAMERA },
    { "sceCameraGetDeviceID", HS_CAMERA },
    { "sceCameraGetDeviceIDWithoutOpen", HS_CAMERA },
    { "sceCameraGetExposureGain", HS_CAMERA },
    { "sceCameraGetGamma", HS_CAMERA },
    { "sceCameraGetHue", HS_CAMERA },
    { "sceCameraGetLensCorrection", HS_CAMERA },
    { "sceCameraGetMmapConnectedCount", HS_CAMERA },
    { "sceCameraGetProductInfo", HS_CAMERA },
    { "sceCameraGetRegister", HS_CAMERA },
    { "sceCameraGetRegistryInfo", HS_CAMERA },
    { "sceCameraGetSaturation", HS_CAMERA },
    { "sceCameraGetSharpness", HS_CAMERA },
    { "sceCameraGetVrCaptureInfo", HS_CAMERA },
    { "sceCameraGetWhiteBalance", HS_CAMERA },
    { "sceCameraInitializeRegistryCalibData", HS_CAMERA },
    { "sceCameraIsConfigChangeDone", HS_CAMERA },
    { "sceCameraIsValidFrameData", HS_CAMERA },
    { "sceCameraOpenByModuleId", HS_CAMERA },
    { "sceCameraRemoveAppModuleFocus", HS_CAMERA },
    { "sceCameraSetAppModuleFocus", HS_CAMERA },
    { "sceCameraSetAttribute", HS_CAMERA },
    { "sceCameraSetAttributeInternal", HS_CAMERA },
    { "sceCameraSetAutoExposureGain", HS_CAMERA },
    { "sceCameraSetAutoWhiteBalance", HS_CAMERA },
    { "sceCameraSetCalibData", HS_CAMERA },
    { "sceCameraSetConfigInternal", HS_CAMERA },
    { "sceCameraSetContrast", HS_CAMERA },
    { "sceCameraSetDebugStop", HS_CAMERA },
    { "sceCameraSetDefectivePixelCancellation", HS_CAMERA },
    { "sceCameraSetDefectivePixelCancellationInternal", HS_CAMERA },
    { "sceCameraSetExposureGain", HS_CAMERA },
    { "sceCameraSetForceActivate", HS_CAMERA },
    { "sceCameraSetGamma", HS_CAMERA },
    { "sceCameraSetHue", HS_CAMERA },
    { "sceCameraSetLensCorrection", HS_CAMERA },
    { "sceCameraSetLensCorrectionInternal", HS_CAMERA },
    { "sceCameraSetProcessFocus", HS_CAMERA },
    { "sceCameraSetProcessFocusByHandle", HS_CAMERA },
    { "sceCameraSetRegister", HS_CAMERA },
    { "sceCameraSetSaturation", HS_CAMERA },
    { "sceCameraSetSharpness", HS_CAMERA },
    { "sceCameraSetTrackerMode", HS_CAMERA },
    { "sceCameraSetUacModeInternal", HS_CAMERA },
    { "sceCameraSetVideoSyncInternal", HS_CAMERA },
    { "sceCameraSetWhiteBalance", HS_CAMERA },
    { "sceCameraStartByHandle", HS_CAMERA },
    { "sceCameraStopByHandle", HS_CAMERA },
    { "sceVideoOutAddBuffer", HS_VIDEO },
    { "sceVideoOutAddBuffer4k2kPrivilege", HS_VIDEO },
    { "sceVideoOutAddBufferYccPrivilege", HS_VIDEO },
    { "sceVideoOutAddDisplayPositionEvent", HS_VIDEO },
    { "sceVideoOutAddDriver", HS_VIDEO },
#ifndef AC7      // espera.h
    { "sceVideoOutAddFlipEvent", HS_VIDEO },
#endif
    { "sceVideoOutAddPreVblankStartEvent", HS_VIDEO },
    { "sceVideoOutAddS3dHmdPrivilege", HS_VIDEO },
    { "sceVideoOutAddSetModeEvent", HS_VIDEO },
    { "sceVideoOutAddStereoBuffer", HS_VIDEO },
#ifndef AC7      // espera.h
    { "sceVideoOutAddVblankEvent", HS_VIDEO },
#endif
    { "sceVideoOutAdjustColor_", HS_VIDEO },
    { "sceVideoOutBufferAttribute", HS_VIDEO },
    { "sceVideoOutColorSettingsSetGamma_", HS_VIDEO },
    { "sceVideoOutConfigureOptionsInitialize_", HS_VIDEO },
    { "sceVideoOutConfigureOutputModeExSubmitDoneUnsafe_", HS_VIDEO },
    { "sceVideoOutConfigureOutputModeEx_", HS_VIDEO },
    { "sceVideoOutControlHdcpEncryption", HS_VIDEO },
    { "sceVideoOutCursorDisable", HS_VIDEO },
    { "sceVideoOutCursorEnable", HS_VIDEO },
    { "sceVideoOutCursorIsUpdatePending", HS_VIDEO },
    { "sceVideoOutCursorSet2xMagnify", HS_VIDEO },
    { "sceVideoOutCursorSetHotSpot", HS_VIDEO },
    { "sceVideoOutCursorSetImageAddress", HS_VIDEO },
    { "sceVideoOutCursorSetPosition", HS_VIDEO },
    { "sceVideoOutCursorSetPositionStereo", HS_VIDEO },
    { "sceVideoOutCurveSamplePointsCalc_", HS_VIDEO },
    { "sceVideoOutDeleteDisplayPositionEvent", HS_VIDEO },
    { "sceVideoOutDeleteDriver", HS_VIDEO },
    { "sceVideoOutDeleteFlipEvent", HS_VIDEO },
    { "sceVideoOutDeletePreVblankStartEvent", HS_VIDEO },
    { "sceVideoOutDeleteSetModeEvent", HS_VIDEO },
    { "sceVideoOutDeleteVblankEvent", HS_VIDEO },
    { "sceVideoOutGetBufferInformation", HS_VIDEO },
    { "sceVideoOutGetBufferLabelAddress", HS_VIDEO },
    { "sceVideoOutGetCoredumpOutputMode", HS_VIDEO },
    { "sceVideoOutGetCurrentOutputMode_", HS_VIDEO },
    { "sceVideoOutGetDeviceInfoExOts_", HS_VIDEO },
    { "sceVideoOutGetDeviceInfoEx_", HS_VIDEO },
#ifndef AC7
    { "sceVideoOutGetEventCount", HS_VIDEO },
#endif
    { "sceVideoOutGetEventData", HS_VIDEO },
    { "sceVideoOutGetEventId", HS_VIDEO },
    { "sceVideoOutGetHdmiKsvList_", HS_VIDEO },
    { "sceVideoOutGetHdmiMonitorInfoNoMask_", HS_VIDEO },
    { "sceVideoOutGetHdmiMonitorInfo_", HS_VIDEO },
    { "sceVideoOutGetPortStatusInfoByBusSpecifier_", HS_VIDEO },
    { "sceVideoOutGetPortStatusInfo_", HS_VIDEO },
    { "sceVideoOutGetStatusForWebcore", HS_VIDEO },
    { "sceVideoOutGetVideoOutModeByBusSpecifier_", HS_VIDEO },
    { "sceVideoOutHdmiMonitorInfoIsSupportedHdcpVersion_", HS_VIDEO },
    { "sceVideoOutHdmiMonitorInfoIsSupportedVideoOutMode_", HS_VIDEO },
#ifndef AC7      // espera.h
    { "sceVideoOutIsFlipPending", HS_VIDEO },
#endif
    { "sceVideoOutLockBuffer", HS_VIDEO },
    { "sceVideoOutRegisterBufferAttribute", HS_VIDEO },
    { "sceVideoOutRegisterStereoBuffers", HS_VIDEO },
    { "sceVideoOutRemoveBuffer", HS_VIDEO },
    { "sceVideoOutSetBlankAfterResume", HS_VIDEO },
    { "sceVideoOutSetDisplayEventPosition", HS_VIDEO },
    { "sceVideoOutSetGamutMetadata_", HS_VIDEO },
    { "sceVideoOutSetToneMap_", HS_VIDEO },
    { "sceVideoOutSetWindowModeMargins", HS_VIDEO },
    { "sceVideoOutSubmitChangeBufferAttribute", HS_VIDEO },
    { "sceVideoOutSubmitEopFlip", HS_VIDEO },
    { "sceVideoOutUnlockBuffer", HS_VIDEO },
    { "sceVideoOutUnregisterBufferAttribute", HS_VIDEO },
    { "sceUserServiceGetAccessibilityKeyremapData", HS_USER },
    { "sceUserServiceGetAccessibilityKeyremapEnable", HS_USER },
    { "sceUserServiceGetAccessibilityZoom", HS_USER },
    { "sceUserServiceGetAccountRemarks", HS_USER },
    { "sceUserServiceGetAgeVerified", HS_USER },
    { "sceUserServiceGetAppSortOrder", HS_USER },
    { "sceUserServiceGetAppearOfflineSetting", HS_USER },
    { "sceUserServiceGetAutoLoginEnabled", HS_USER },
    { "sceUserServiceGetCreatedVersion", HS_USER },
    { "sceUserServiceGetCurrentUserGroupIndex", HS_USER },
    { "sceUserServiceGetDefaultNewUserGroupName", HS_USER },
    { "sceUserServiceGetDeletedUserInfo", HS_USER },
    { "sceUserServiceGetDiscPlayerFlag", HS_USER },
    { "sceUserServiceGetEventCalendarType", HS_USER },
    { "sceUserServiceGetEventFilterTeamEvent", HS_USER },
    { "sceUserServiceGetEventSortEvent", HS_USER },
    { "sceUserServiceGetEventSortTitle", HS_USER },
    { "sceUserServiceGetEventUiFlag", HS_USER },
    { "sceUserServiceGetEventVsh", HS_USER },
    { "sceUserServiceGetFaceRecognitionDeleteCount", HS_USER },
    { "sceUserServiceGetFaceRecognitionRegisterCount", HS_USER },
    { "sceUserServiceGetFileBrowserFilter", HS_USER },
    { "sceUserServiceGetFileBrowserSortContent", HS_USER },
    { "sceUserServiceGetFileBrowserSortTitle", HS_USER },
    { "sceUserServiceGetFileSelectorFilter", HS_USER },
    { "sceUserServiceGetFileSelectorSortContent", HS_USER },
    { "sceUserServiceGetFileSelectorSortTitle", HS_USER },
    { "sceUserServiceGetForegroundUser", HS_USER },
    { "sceUserServiceGetFriendCustomListLastFocus", HS_USER },
    { "sceUserServiceGetFriendFlag", HS_USER },
    { "sceUserServiceGetGlsAccessTokenNiconicoLive", HS_USER },
    { "sceUserServiceGetGlsAccessTokenTwitch", HS_USER },
    { "sceUserServiceGetGlsAccessTokenUstream", HS_USER },
    { "sceUserServiceGetGlsAnonymousUserId", HS_USER },
    { "sceUserServiceGetGlsBcTags", HS_USER },
    { "sceUserServiceGetGlsBcTitle", HS_USER },
    { "sceUserServiceGetGlsBroadcastChannel", HS_USER },
    { "sceUserServiceGetGlsBroadcastService", HS_USER },
    { "sceUserServiceGetGlsBroadcastUiLayout", HS_USER },
    { "sceUserServiceGetGlsBroadcastersComment", HS_USER },
    { "sceUserServiceGetGlsBroadcastersCommentColor", HS_USER },
    { "sceUserServiceGetGlsCamCrop", HS_USER },
    { "sceUserServiceGetGlsCameraBgFilter", HS_USER },
    { "sceUserServiceGetGlsCameraBrightness", HS_USER },
    { "sceUserServiceGetGlsCameraChromaKeyLevel", HS_USER },
    { "sceUserServiceGetGlsCameraContrast", HS_USER },
    { "sceUserServiceGetGlsCameraDepthLevel", HS_USER },
    { "sceUserServiceGetGlsCameraEdgeLevel", HS_USER },
    { "sceUserServiceGetGlsCameraEffect", HS_USER },
    { "sceUserServiceGetGlsCameraEliminationLevel", HS_USER },
    { "sceUserServiceGetGlsCameraPosition", HS_USER },
    { "sceUserServiceGetGlsCameraReflection", HS_USER },
    { "sceUserServiceGetGlsCameraSize", HS_USER },
    { "sceUserServiceGetGlsCameraTransparency", HS_USER },
    { "sceUserServiceGetGlsCommunityId", HS_USER },
    { "sceUserServiceGetGlsFloatingMessage", HS_USER },
    { "sceUserServiceGetGlsHintFlag", HS_USER },
    { "sceUserServiceGetGlsInitSpectating", HS_USER },
    { "sceUserServiceGetGlsIsCameraHidden", HS_USER },
    { "sceUserServiceGetGlsIsFacebookEnabled", HS_USER },
    { "sceUserServiceGetGlsIsMuteEnabled", HS_USER },
    { "sceUserServiceGetGlsIsRecDisabled", HS_USER },
    { "sceUserServiceGetGlsIsRecievedMessageHidden", HS_USER },
    { "sceUserServiceGetGlsIsTwitterEnabled", HS_USER },
    { "sceUserServiceGetGlsLanguageFilter", HS_USER },
    { "sceUserServiceGetGlsLfpsSortOrder", HS_USER },
    { "sceUserServiceGetGlsLiveQuality", HS_USER },
    { "sceUserServiceGetGlsLiveQuality2", HS_USER },
    { "sceUserServiceGetGlsLiveQuality3", HS_USER },
    { "sceUserServiceGetGlsLiveQuality4", HS_USER },
    { "sceUserServiceGetGlsLiveQuality5", HS_USER },
    { "sceUserServiceGetGlsMessageFilterLevel", HS_USER },
    { "sceUserServiceGetGlsTtsFlags", HS_USER },
    { "sceUserServiceGetGlsTtsPitch", HS_USER },
    { "sceUserServiceGetGlsTtsSpeed", HS_USER },
    { "sceUserServiceGetGlsTtsVolume", HS_USER },
    { "sceUserServiceGetHmuBrightness", HS_USER },
    { "sceUserServiceGetHmuZoom", HS_USER },
    { "sceUserServiceGetHoldAudioOutDevice", HS_USER },
    { "sceUserServiceGetHomeDirectory", HS_USER },
    { "sceUserServiceGetIPDLeft", HS_USER },
    { "sceUserServiceGetIPDRight", HS_USER },
    { "sceUserServiceGetImeAutoCapitalEnabled", HS_USER },
    { "sceUserServiceGetImeInitFlag", HS_USER },
    { "sceUserServiceGetImeInputType", HS_USER },
    { "sceUserServiceGetImeLastUnit", HS_USER },
    { "sceUserServiceGetImePointerMode", HS_USER },
    { "sceUserServiceGetImePredictiveTextEnabled", HS_USER },
    { "sceUserServiceGetImeRunCount", HS_USER },
    { "sceUserServiceGetIsFakePlus", HS_USER },
    { "sceUserServiceGetIsQuickSignup", HS_USER },
    { "sceUserServiceGetIsRemotePlayAllowed", HS_USER },
    { "sceUserServiceGetJapaneseInputType", HS_USER },
    { "sceUserServiceGetKeyRepeatSpeed", HS_USER },
    { "sceUserServiceGetKeyRepeatStartingTime", HS_USER },
    { "sceUserServiceGetKeyboardType", HS_USER },
    { "sceUserServiceGetKratosPrimaryUser", HS_USER },
    { "sceUserServiceGetLastLoginOrder", HS_USER },
    { "sceUserServiceGetLightBarBaseBrightness", HS_USER },
    { "sceUserServiceGetLoginFlag", HS_USER },
    { "sceUserServiceGetMicLevel", HS_USER },
    { "sceUserServiceGetMouseHandType", HS_USER },
    { "sceUserServiceGetMousePointerSpeed", HS_USER },
    { "sceUserServiceGetNotificationBehavior", HS_USER },
    { "sceUserServiceGetNotificationSettings", HS_USER },
    { "sceUserServiceGetNpAccountId", HS_USER },
    { "sceUserServiceGetNpAccountUpgradeFlag", HS_USER },
    { "sceUserServiceGetNpAuthErrorFlag", HS_USER },
    { "sceUserServiceGetNpEnv", HS_USER },
    { "sceUserServiceGetNpLoginId", HS_USER },
    { "sceUserServiceGetNpOfflineAccountAdult", HS_USER },
    { "sceUserServiceGetNpOfflineAccountId", HS_USER },
    { "sceUserServiceGetNpSubAccount", HS_USER },
    { "sceUserServiceGetPadSpeakerVolume", HS_USER },
    { "sceUserServiceGetParentalBdAge", HS_USER },
    { "sceUserServiceGetParentalBrowser", HS_USER },
    { "sceUserServiceGetParentalDvd", HS_USER },
    { "sceUserServiceGetParentalDvdRegion", HS_USER },
    { "sceUserServiceGetParentalGame", HS_USER },
    { "sceUserServiceGetParentalMorpheus", HS_USER },
    { "sceUserServiceGetPartyMuteList", HS_USER },
    { "sceUserServiceGetPartyMuteListA", HS_USER },
    { "sceUserServiceGetPartySettingFlags", HS_USER },
    { "sceUserServiceGetPasscode", HS_USER },
    { "sceUserServiceGetPlayTogetherFlags", HS_USER },
    { "sceUserServiceGetPsnPasswordForDebug", HS_USER },
    { "sceUserServiceGetRegisteredHomeUserIdList", HS_USER },
    { "sceUserServiceGetRegisteredUserIdList", HS_USER },
    { "sceUserServiceGetSaveDataAutoUpload", HS_USER },
    { "sceUserServiceGetSaveDataSort", HS_USER },
    { "sceUserServiceGetSaveDataTutorialFlag", HS_USER },
    { "sceUserServiceGetSecureHomeDirectory", HS_USER },
    { "sceUserServiceGetShareButtonAssign", HS_USER },
    { "sceUserServiceGetShareDailymotionAccessToken", HS_USER },
    { "sceUserServiceGetShareDailymotionRefreshToken", HS_USER },
    { "sceUserServiceGetSharePlayFlags", HS_USER },
    { "sceUserServiceGetSharePlayFramerateHost", HS_USER },
    { "sceUserServiceGetSharePlayResolutionHost", HS_USER },
    { "sceUserServiceGetShareStatus", HS_USER },
    { "sceUserServiceGetShareStatus2", HS_USER },
    { "sceUserServiceGetSystemLoggerHashedAccountId", HS_USER },
    { "sceUserServiceGetSystemLoggerHashedAccountIdClockType", HS_USER },
    { "sceUserServiceGetSystemLoggerHashedAccountIdParam", HS_USER },
    { "sceUserServiceGetSystemLoggerHashedAccountIdTtl", HS_USER },
    { "sceUserServiceGetTeamShowAboutTeam", HS_USER },
    { "sceUserServiceGetThemeBgImageDimmer", HS_USER },
    { "sceUserServiceGetThemeBgImageWaveColor", HS_USER },
    { "sceUserServiceGetThemeBgImageZoom", HS_USER },
    { "sceUserServiceGetThemeEntitlementId", HS_USER },
    { "sceUserServiceGetThemeHomeShareOwner", HS_USER },
    { "sceUserServiceGetThemeTextShadow", HS_USER },
    { "sceUserServiceGetThemeWaveColor", HS_USER },
    { "sceUserServiceGetTopMenuLimitItem", HS_USER },
    { "sceUserServiceGetTopMenuNotificationFlag", HS_USER },
    { "sceUserServiceGetTopMenuTutorialFlag", HS_USER },
    { "sceUserServiceGetTraditionalChineseInputType", HS_USER },
    { "sceUserServiceGetUserColor", HS_USER },
    { "sceUserServiceGetUserGroupName", HS_USER },
    { "sceUserServiceGetUserGroupNameList", HS_USER },
    { "sceUserServiceGetUserGroupNum", HS_USER },
    { "sceUserServiceGetUserName", HS_USER },
    { "sceUserServiceGetUserStatus", HS_USER },
    { "sceUserServiceGetVibrationEnabled", HS_USER },
    { "sceUserServiceGetVoiceRecognitionTutorialState", HS_USER },
    { "sceUserServiceGetVolumeForController", HS_USER },
    { "sceUserServiceGetVolumeForGenericUSB", HS_USER },
    { "sceUserServiceGetVolumeForMorpheusSidetone", HS_USER },
    { "sceUserServiceGetVolumeForSidetone", HS_USER },
};
static uint64_t inv_addr[INV_N];
static bool inv_seen[INV_N];

static void inv_run(uint32_t libs, const uint64_t (*seg)[2], size_t nseg)
{
    uint64_t t = hs.now_us(), lo = ~0ull, hi = 0;
    for (int i = 0; i < INV_N; i++) {
        inv_addr[i] = 0; inv_seen[i] = false;
        if (!(libs >> inv_f[i].lib & 1) || hs_mod[inv_f[i].lib] < 0) continue;
        int32_t err = 0;
        uint64_t v = (uint64_t)hs.symbol(hs_mod[inv_f[i].lib], inv_f[i].name, &err);
        if (v) { inv_addr[i] = v; if (v < lo) lo = v; if (v > hi) hi = v; }
    }
    bool ok = true;
    for (size_t g = 0; hi && g < nseg; g++) {
        uint64_t p = (seg[g][0] + 7) & ~7ull, end = seg[g][1];
        while (p + 8 <= end) {
            uint64_t s, e; int32_t prot;
            if (!hs.range(p, &s, &e, &prot) || e <= p) { ok = false; break; }
            if (e > end) e = end;
            if ((prot & HS_R) && !(prot & HS_X))
                for (uint64_t q = p; q + 8 <= e; q += 8) {
                    uint64_t v = *(volatile uint64_t *)q;
                    if (v - lo > hi - lo) continue;
                    for (int i = 0; i < INV_N; i++) if (v == inv_addr[i]) inv_seen[i] = true;
                }
            p = e;
        }
    }
    for (int l = 0; l < HS_NLIB; l++) {
        if (!(libs >> l & 1)) continue;
        int known = 0, n = 0;
        for (int i = 0; i < INV_N; i++) if (inv_f[i].lib == l && inv_addr[i]) known++;
        mw_line(t); mw_s("INVENTARIO "); mw_s(hs_libname[l]);
        if (hs_mod[l] < 0) { mw_s(": no cargada, sin datos\n"); continue; }
        mw_s(" (localizadas="); mw_u((uint64_t)known); mw_s("), importadas sin gancho:");
        for (int i = 0; i < INV_N; i++) if (inv_f[i].lib == l && inv_seen[i]) { mw_c(' '); mw_s(inv_f[i].name); n++; }
        mw_s(n ? "\n" : " ninguna\n");
    }
    if (!ok) { mw_line(t); mw_s("ERROR inventario incompleto\n"); }
    mw_flush();
}

// v1.19: la libreria de seguimiento se carga medio segundo al arrancar, antes que la del visor.
// Solo lectura: que funciones suyas tiene enlazadas el juego en ese momento. No pone ganchos.
// Devuelve cuantas ha encontrado.
static int inv_tracker(int32_t module, const uint64_t (*seg)[2], size_t nseg)
{
    static uint64_t ad[HS_NFUNC]; static bool seen[HS_NFUNC];
    uint64_t lo = ~0ull, hi = 0; int known = 0, n = 0; bool ok = true;
    for (int i = 0; i < HS_NFUNC; i++) {
        int32_t err = 0;
        ad[i] = hs_f[i].lib == HS_TRACKER ? (uint64_t)hs.symbol(module, hs_f[i].name, &err) : 0; seen[i] = false;
        if (ad[i]) { known++; if (ad[i] < lo) lo = ad[i]; if (ad[i] > hi) hi = ad[i]; }
    }
    for (size_t g = 0; hi && g < nseg; g++)
        for (uint64_t p = (seg[g][0] + 7) & ~7ull; p + 8 <= seg[g][1]; ) {
            uint64_t s, e; int32_t prot;
            if (!hs.range(p, &s, &e, &prot) || e <= p) { ok = false; break; }
            if (e > seg[g][1]) e = seg[g][1];
            if ((prot & HS_R) && !(prot & HS_X))
                for (uint64_t q = p; q + 8 <= e; q += 8) {
                    uint64_t v = *(volatile uint64_t *)q;
                    if (v - lo > hi - lo) continue;
                    for (int i = 0; i < HS_NFUNC; i++) if (ad[i] && v == ad[i]) seen[i] = true;
                }
            p = e;
        }
    mw_line(hs.now_us()); mw_s("SEGUIMIENTO AL ARRANCAR (localizadas="); mw_u((uint64_t)known); mw_s("), importadas:");
    for (int i = 0; i < HS_NFUNC; i++) if (seen[i]) { mw_c(' '); mw_s(hs_f[i].name); n++; }
    mw_s(n ? "\n" : " ninguna enlazada en este momento (no concluyente)\n");
    if (!ok) { mw_line(hs.now_us()); mw_s("ERROR inventario incompleto\n"); }
    mw_flush();
    return n;
}
