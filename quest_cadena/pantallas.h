// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// pantallas.h: presentacion, espera y "Acerca de". Un panel fijo delante, dibujado por el propio Android (Canvas) solo cuando cambia.
// Durante la partida solo se entrega mientras nuestro menu esta abierto.
#pragma once
#include <android/asset_manager.h>
#include <android/bitmap.h>
#include <string>
#include <map>
#include "textos.h"
#define PN_W 1400
#define PN_H 900
struct Panel {
    XrSwapchain sc{}; std::vector<XrSwapchainImageOpenGLESKHR> im; std::map<std::string, std::string> k; std::vector<std::string> about; std::vector<uint8_t> px;
    int page = 0, shown = -100; uint64_t until = 0; bool ok = false, placed = false; XrPosef at{{0, 0, 0, 1}, {0, 0, -2}};      // page: 0 presentacion, 1 espera, 2... acerca de
};
static std::string pn_file(AAssetManager *m, const char *n) { std::string s; if (AAsset *a = AAssetManager_open(m, n, AASSET_MODE_BUFFER)) { s.assign((const char *)AAsset_getBuffer(a), (size_t)AAsset_getLength(a)); AAsset_close(a); } return s; }
static void pn_load(Panel &p, AAssetManager *m)
{
    p.k = { {"nombre", "TwinFrameXR"}, {"firma", "OneLunchMan"}, {"segundos", "3"} };
    std::string s = pn_file(m, "marca.txt"), l; s += '\n';
    for (char c : s) { if (c == '\r') continue; if (c != '\n') { l += c; continue; } size_t e = l.find('='); if (!l.empty() && l[0] != '#' && e != std::string::npos) p.k[l.substr(0, e)] = l.substr(e + 1); l.clear(); }
    s = pn_file(m, "acerca_de.txt"); std::string t; for (char c : s) if (c != '\r') t += c;
    for (auto &q : p.k) for (size_t i; (i = t.find("{" + q.first + "}")) != std::string::npos; ) t.replace(i, q.first.size() + 2, q.second);
    for (size_t i; (i = t.find("\n---\n")) != std::string::npos; t.erase(0, i + 5)) p.about.push_back(t.substr(0, i));
    if (!t.empty()) p.about.push_back(t);
}
struct Pen { JNIEnv *e; jobject cv; };
static jobject pn_static(JNIEnv *e, const char *c, const char *f, const char *t) { jclass k = e->FindClass(c); jfieldID i = k ? e->GetStaticFieldID(k, f, t) : nullptr; return i ? e->GetStaticObjectField(k, i) : nullptr; }
static jobject pn_paint(JNIEnv *e, float size, uint32_t color, bool bold)
{
    jclass c = e->FindClass("android/text/TextPaint"); jobject p = e->NewObject(c, e->GetMethodID(c, "<init>", "(I)V"), 1);
    e->CallVoidMethod(p, e->GetMethodID(c, "setTextSize", "(F)V"), size); e->CallVoidMethod(p, e->GetMethodID(c, "setColor", "(I)V"), (jint)color);
    if (bold) e->CallObjectMethod(p, e->GetMethodID(c, "setTypeface", "(Landroid/graphics/Typeface;)Landroid/graphics/Typeface;"), pn_static(e, "android/graphics/Typeface", "DEFAULT_BOLD", "Landroid/graphics/Typeface;"));
    return p;
}
// Texto con saltos de linea automaticos. Devuelve la altura que ocupa.
static float pn_text(Pen &g, const std::string &s, float x, float y, float w, float size, uint32_t color, bool bold = false, bool center = true)
{
    JNIEnv *e = g.e; jstring t = e->NewStringUTF(s.c_str()); jclass b = e->FindClass("android/text/StaticLayout$Builder"), l = e->FindClass("android/text/StaticLayout"), c = e->FindClass("android/graphics/Canvas"); if (e->ExceptionCheck()) return 0;
    jobject o = e->CallStaticObjectMethod(b, e->GetStaticMethodID(b, "obtain", "(Ljava/lang/CharSequence;IILandroid/text/TextPaint;I)Landroid/text/StaticLayout$Builder;"), t, 0, e->GetStringLength(t), pn_paint(e, size, color, bold), (jint)w); if (e->ExceptionCheck()) return 0;
    if (center) e->CallObjectMethod(o, e->GetMethodID(b, "setAlignment", "(Landroid/text/Layout$Alignment;)Landroid/text/StaticLayout$Builder;"), pn_static(e, "android/text/Layout$Alignment", "ALIGN_CENTER", "Landroid/text/Layout$Alignment;"));
    e->CallObjectMethod(o, e->GetMethodID(b, "setLineSpacing", "(FF)Landroid/text/StaticLayout$Builder;"), 0.f, 1.15f);
    jobject q = e->CallObjectMethod(o, e->GetMethodID(b, "build", "()Landroid/text/StaticLayout;")); if (e->ExceptionCheck() || !q) return 0;
    jmethodID mv = e->GetMethodID(c, "translate", "(FF)V"); e->CallVoidMethod(g.cv, mv, x, y); e->CallVoidMethod(q, e->GetMethodID(l, "draw", "(Landroid/graphics/Canvas;)V"), g.cv); e->CallVoidMethod(g.cv, mv, -x, -y);
    return (float)e->CallIntMethod(q, e->GetMethodID(l, "getHeight", "()I"));
}
static void pn_rect(Pen &g, float x0, float y0, float x1, float y1, uint32_t color)
{ jclass c = g.e->FindClass("android/graphics/Canvas"); g.e->CallVoidMethod(g.cv, g.e->GetMethodID(c, "drawRect", "(FFFFLandroid/graphics/Paint;)V"), x0, y0, x1, y1, pn_paint(g.e, 10, color, false)); }
static uint32_t pn_color(Panel &p, const char *n, uint32_t d) { auto i = p.k.find(n); return i == p.k.end() ? d : 0xff000000u | (uint32_t)strtoul(i->second.c_str(), nullptr, 16); }
static void pn_round(Pen &g, float x0, float y0, float x1, float y1, float rad, float line, uint32_t color)       // line 0: relleno
{
    JNIEnv *e = g.e; jobject p = pn_paint(e, 10, color, false); jclass c = e->FindClass("android/graphics/Paint"), k = e->FindClass("android/graphics/Canvas");
    if (line > 0) { e->CallVoidMethod(p, e->GetMethodID(c, "setStyle", "(Landroid/graphics/Paint$Style;)V"), pn_static(e, "android/graphics/Paint$Style", "STROKE", "Landroid/graphics/Paint$Style;")); e->CallVoidMethod(p, e->GetMethodID(c, "setStrokeWidth", "(F)V"), line); }
    e->CallVoidMethod(g.cv, e->GetMethodID(k, "drawRoundRect", "(FFFFFFLandroid/graphics/Paint;)V"), x0, y0, x1, y1, rad, rad, p);
}
// Logotipo propio: dos marcos entrelazados, uno por ojo. x: centro; y: borde de arriba; s: escala.
static void pn_logo(Pen &g, float x, float y, float s, uint32_t c1, uint32_t c2)
{
    JNIEnv *e = g.e; jclass k = e->FindClass("android/graphics/Canvas"); const float L = 26 * s, R = 56 * s, ax = x - 210 * s, ay = y + 13 * s, bx = x - 60 * s, by = ay + 40 * s, W = 270 * s, H = 240 * s, q = R;
    pn_round(g, bx, by, ax + W, ay + H, R, 0, 0xff303642); pn_rect(g, bx, ay + H - q, bx + q, ay + H, 0xff303642); pn_rect(g, ax + W - q, by, ax + W, by + q, 0xff303642);
    pn_round(g, ax, ay, ax + W, ay + H, R, L, c1); pn_round(g, bx, by, bx + W, by + H, R, L, c2);
    e->CallIntMethod(g.cv, e->GetMethodID(k, "save", "()I")); e->CallBooleanMethod(g.cv, e->GetMethodID(k, "clipRect", "(FFFF)Z"), ax + W / 2, ay - L, ax + W + L, ay + H / 2);      // arriba a la derecha pasa por delante el primero
    pn_round(g, ax, ay, ax + W, ay + H, R, L, c1); e->CallVoidMethod(g.cv, e->GetMethodID(k, "restore", "()V"));
}
// El nombre centrado en x, con "XR" final en color si lo lleva.
static void pn_name(Pen &g, const std::string &n, float x, float base, float size, uint32_t c, uint32_t cx)
{
    JNIEnv *e = g.e; size_t m = n.size() > 2 && n.substr(n.size() - 2) == "XR" ? n.size() - 2 : n.size(); jstring a = e->NewStringUTF(n.substr(0, m).c_str()), b = e->NewStringUTF(n.substr(m).c_str());
    jobject p = pn_paint(e, size, c, true), q = pn_paint(e, size, cx, true); jclass k = e->FindClass("android/graphics/Paint"), v = e->FindClass("android/graphics/Canvas"); jmethodID w = e->GetMethodID(k, "measureText", "(Ljava/lang/String;)F"), d = e->GetMethodID(v, "drawText", "(Ljava/lang/String;FFLandroid/graphics/Paint;)V");
    float wa = e->CallFloatMethod(p, w, a), wb = e->CallFloatMethod(q, w, b); e->CallVoidMethod(g.cv, d, a, x - (wa + wb) / 2, base, p); e->CallVoidMethod(g.cv, d, b, x - (wa + wb) / 2 + wa, base, q);
}
// v1.37: lo que se dice mientras no hay imagen, segun lo que cuenta la PS4. state: 0 buscando, 1 conectada, 2 sin red; mas code << 2, segundos << 8 pregunta (reactivar o salir) << 20 y lleva rato buscando << 21.
// Los textos estan en textos.h, el mismo archivo que usa la PS4.
struct Wait { std::string big, small_; bool bad; };
static Wait pn_wait(int state)
{
    const int c = state >> 2 & 63, n = state >> 8 & 4095; const bool ask = state >> 20 & 1; const char *t = TX_FOUND; bool bad = false; char s[256];
    if ((state & 3) == 2) { t = TX_NONET; bad = true; }
    else if ((state & 3) == 0) t = state >> 21 & 1 ? TX_SEARCH2 : TX_SEARCH;
    else switch (c) {
    case CS_MENU: t = TX_MENU; break;
    case CS_COUNT: t = TX_COUNT_S; break;
    case CS_VR: t = ask ? TX_ASK_EXIT : TX_WAIT; bad = ask; break;
    case CS_DONE: t = TX_DONE; break;
    case CS_LOCK: t = ask ? TX_ASK_REARM : TX_LOCK_A; bad = true; break;
    case CS_REARMED: t = TX_REARMED; break;
    case CS_OTHER: t = TX_OTHER; bad = true; break;
    case CS_LATE: t = TX_LATE; bad = true; break;
    case CS_ERROR: t = TX_ERROR; bad = true; break;
    default: break;
    }
    if (c == CS_COUNT && (state & 3) == 1) { snprintf(s, sizeof s, TX_COUNT_S, n); t = s; }
    std::string a = t; size_t k = a.find('\n'); return { a.substr(0, k), k == std::string::npos ? "" : a.substr(k + 1), bad };
}
static bool pn_draw(JNIEnv *e, Panel &p, int page, int state, const Menu *mn, const Tester *te, const char *note = nullptr)       // al recuerdo p.px, de abajo arriba como lo quiere OpenGL
{
    const uint32_t CY = pn_color(p, "color1", 0xff22e0ff), VI = pn_color(p, "color2", 0xff9b5cff), WH = 0xfff2f6ff, GR = 0xff9aa6bd; auto &k = p.k; bool ok = false;
    if (e->PushLocalFrame(256)) { e->ExceptionClear(); return false; }
    jclass bc = e->FindClass("android/graphics/Bitmap"), cc = e->FindClass("android/graphics/Canvas"); jobject bm = e->CallStaticObjectMethod(bc, e->GetStaticMethodID(bc, "createBitmap", "(IILandroid/graphics/Bitmap$Config;)Landroid/graphics/Bitmap;"), PN_W, PN_H, pn_static(e, "android/graphics/Bitmap$Config", "ARGB_8888", "Landroid/graphics/Bitmap$Config;"));
    if (bm && !e->ExceptionCheck()) {
        Pen g{e, e->NewObject(cc, e->GetMethodID(cc, "<init>", "(Landroid/graphics/Bitmap;)V"), bm)}; e->CallVoidMethod(g.cv, e->GetMethodID(cc, "drawColor", "(I)V"), (jint)0); if (!note) pn_round(g, 0, 0, PN_W, PN_H, 64, 0, 0xff0b111d);      // v1.46: esquinas redondeadas, y fuera de ellas nada
        if (note) { pn_round(g, 20, 20, PN_W - 20, 150, 30, 0, 0xff3a2a10); pn_text(g, note, 40, 52, PN_W - 80, 52, 0xffffd27a, true); }
        else if (te) {
            static const struct { uint32_t b; const char *ps, *q; float x, y; } B[20] = {
                { PB_TRI, "TRIÁNGULO", "Y", 1040, 190 }, { PB_CIR, "CÍRCULO", "B", 1040, 250 }, { PB_CRO, "CRUZ", "A", 1040, 310 }, { PB_SQU, "CUADRADO", "X", 1040, 370 },
                { PB_UP, "ARRIBA", "menú + joy. der.", 60, 190 }, { PB_DOWN, "ABAJO", "menú + joy. der.", 60, 250 }, { PB_LEFT, "IZQUIERDA", "menú + joy. der.", 60, 310 }, { PB_RIGHT, "DERECHA", "menú + joy. der.", 60, 370 },
                { PB_L1, "L1", "lateral izq.", 60, 450 }, { PB_L2, "L2", "gatillo izq.", 60, 510 }, { PB_L3, "L3", "clic joy. izq.", 60, 570 }, { 1u << 28, "JOYSTICK IZQ.", "", 60, 630 },
                { PB_R1, "R1", "lateral der.", 1040, 450 }, { PB_R2, "R2", "gatillo der.", 1040, 510 }, { PB_R3, "R3", "clic joy. der.", 1040, 570 }, { 1u << 29, "JOYSTICK DER.", "", 1040, 630 },
                { PB_OPT, "OPTIONS", "toque de menú", 550, 450 }, { 1u << 25, "PANEL IZQ.", "menú + X", 550, 510 }, { 1u << 26, "PANEL CENTRO", "menú + A", 550, 570 }, { 1u << 27, "PANEL DER.", "menú + B", 550, 630 } };
            uint32_t now = te->now | (te->now & PB_TOUCH ? 1u << (24 + te->side) : 0); if (Pad::len(te->st[0] - 128.f, te->st[1] - 128.f) > 30) now |= 1u << 28; if (Pad::len(te->st[2] - 128.f, te->st[3] - 128.f) > 30) now |= 1u << 29;
            pn_text(g, "Prueba de los mandos: botón que recibe la PS4", 100, 40, 1200, 46, WH, true); std::string big = "Pulsa un botón"; uint32_t sel = te->last == PB_TOUCH ? 1u << (24 + te->side) : te->last;
            for (auto &q : B) if (sel && q.b == sel) big = q.ps; pn_text(g, big, 400, 215, 600, 76, te->now ? CY : GR, true); pn_text(g, "Detectados " + std::to_string(te->count()) + " de 20", 400, 335, 600, 40, te->count() == 20 ? 0xff5be38a : GR);
            for (auto &q : B) { bool on = now & q.b, ok2 = te->seen & q.b; pn_round(g, q.x, q.y, q.x + 300, q.y + 52, 12, 0, on ? 0xff1c6fb0 : ok2 ? 0xff17402c : 0xff1a2233); pn_text(g, q.ps, q.x + 12, q.y + 8, 190, 25, on ? WH : ok2 ? 0xff5be38a : GR, true, false); if (*q.q) pn_text(g, q.q, q.x + 175, q.y + 14, 125, 16, GR, false, false); }
            char s[128]; snprintf(s, sizeof s, "L2 %d %%   R2 %d %%      izq. %+d %+d      der. %+d %+d", te->l2 * 100 / 255, te->r2 * 100 / 255, (te->st[0] - 128) * 100 / 127, (128 - te->st[1]) * 100 / 127, (te->st[2] - 128) * 100 / 127, (128 - te->st[3]) * 100 / 127);
            pn_text(g, s, 100, 715, 1200, 34, WH); pn_text(g, "Cruceta: inclina el joystick derecho y, sin soltarlo, pulsa menú. Los gatillos hacen vibrar su mando.\nMantén solo el botón de menú 1 segundo para volver a los ajustes.", 100, 800, 1200, 28, VI);
        } else if (mn) {
            static const char *const nm[MN_N] = { TX_M_BACK, TX_M_CENTER, TX_M_LEVEL, TX_M_SHARP, TX_M_SOUND, TX_M_PADS, TX_M_MOVE, TX_M_AREA, TX_M_REST, TX_M_TEST, TX_M_EXIT }, *const so[3] = { TX_V_BOTH, TX_V_QUEST, TX_V_TV };
            if (mn->sure) {
                pn_text(g, std::string(TX_ASK_EXIT).substr(0, std::string(TX_ASK_EXIT).find('\n')), 100, 150, 1200, 84, 0xffff8f8f, true); pn_text(g, TX_E_WARN, 100, 285, 1200, 38, WH);
                pn_round(g, 130, 540, 680, 670, 24, 0, mn->yes ? 0xff1a2233 : 0xff1c6fb0); pn_text(g, TX_E_NO, 140, 578, 530, 44, mn->yes ? GR : WH, !mn->yes);
                pn_round(g, 720, 540, 1270, 670, 24, 0, mn->yes ? 0xffb03030 : 0xff1a2233); pn_text(g, TX_E_YES, 730, 578, 530, 44, mn->yes ? WH : GR, mn->yes);
                pn_text(g, TX_H_EXIT, 100, 750, 1200, 36, VI);
            } else {
            pn_name(g, k["nombre"], 700, 85, 56, WH, VI); float y = 115;
            for (int i = 0; i < MN_N; i++, y += 46) {
                if (i == MN_EXIT) { pn_rect(g, 110, y + 10, 1290, y + 13, 0xff5a3038); y += 24; }      // aparte del resto
                if (i == MN_CENTER) { pn_text(g, TX_M_META, 145, y + 1, 1145, 34, VI, false, false); continue; }
                bool on = i == mn->sel; if (on) pn_round(g, 110, y, 1290, y + 44, 14, 0, i == MN_EXIT ? 0xff5a2028 : 0xff1d2a44);
                std::string v = i == MN_LEVEL ? mn->want > CAD_LEVELS ? std::string(TX_V_CENTER) + (mn->want == 6 ? "55°" : mn->want == 7 ? "60°" : mn->want == 8 ? "65°" : "82° (!)") : mn->want ? std::to_string(mn->want) + TX_V_OF5 : TX_V_AUTO : i == MN_SHARP ? mn->sharp ? TX_V_YES : TX_V_NO : i == MN_MOVE ? mn->move ? TX_V_YES : TX_V_NO : i == MN_AREA ? mn->area ? TX_V_YES : TX_V_NO : i == MN_REST ? mn->rest ? TX_V_YES : TX_V_NO : i == MN_SOUND ? so[mn->sound] : i == MN_PADS ? mn->pads ? TX_V_YES : TX_V_DS4 : "";
                pn_text(g, nm[i], 145, y + 1, 640, 34, i == MN_EXIT ? 0xffff8f8f : on ? CY : WH, on, false); if (!v.empty()) pn_text(g, on ? "<  " + v + "  >" : v, 790, y + 1, 470, 34, on ? CY : GR, on);
            }
            pn_text(g, TX_H_MENU, 100, 672, 1200, 32, VI);
            if (mn->mins) { char s[64]; snprintf(s, sizeof s, TX_H_PLAYED, mn->mins / 60, mn->mins % 60); pn_text(g, s, 900, 40, 400, 30, GR); }
            if (mn->want == CAD_MENU) pn_text(g, TX_H_82, 100, 745, 1200, 34, 0xffffd27a); else
            pn_text(g, TX_H_PADS, 100, 745, 1200, 32, GR);
            }
        } else if (page == 0) {
            pn_logo(g, 700, 80, .9f, CY, VI); pn_name(g, k["nombre"], 700, 460, 92, WH, VI); pn_text(g, "by " + k["firma"], 100, 485, 1200, 40, GR);
            pn_text(g, k["lema"], 100, 575, 1200, 46, CY); pn_text(g, k["desarrollo"], 100, 680, 1200, 32, GR); pn_text(g, k["proyecto"], 100, 730, 1200, 32, GR); pn_text(g, k["aviso"], 100, 795, 1200, 30, GR);
        } else if (page == 1) {
            pn_logo(g, 700, 50, .55f, CY, VI); pn_name(g, k["nombre"], 700, 300, 70, WH, VI); pn_text(g, "by " + k["firma"], 100, 318, 1200, 34, GR);
            Wait w = pn_wait(state); pn_text(g, w.big, 100, 450, 1200, 60, w.bad ? 0xffffb36b : state & 3 ? CY : WH, true); pn_text(g, w.small_, 100, 555, 1200, 38, WH);
            pn_text(g, TX_H_ABOUT, 100, 790, 1200, 36, VI);
        } else {
            float y = 70; y += pn_text(g, k["nombre"] + " by " + k["firma"], 110, y, 1180, 62, WH, true, false) + 18; pn_rect(g, 110, y, 260, y + 4, CY); pn_rect(g, 260, y, 410, y + 4, VI);
            pn_text(g, p.about[(size_t)page - 2], 110, y + 34, 1180, 33, 0xffd5dcea, false, false);
            pn_text(g, "B o Y: " + std::string(page - 1 < (int)p.about.size() ? "siguiente" : "volver") + "      A o X: cerrar", 110, 825, 1180, 34, VI, false, false);
        }
        void *a = nullptr; AndroidBitmapInfo bi{};
        if (!e->ExceptionCheck() && !AndroidBitmap_getInfo(e, bm, &bi) && bi.width == PN_W && bi.height == PN_H && !AndroidBitmap_lockPixels(e, bm, &a)) {
            p.px.resize(PN_W * PN_H * 4); for (uint32_t y = 0; y < PN_H; y++) memcpy(&p.px[(size_t)(PN_H - 1 - y) * PN_W * 4], (uint8_t *)a + y * bi.stride, PN_W * 4);
            AndroidBitmap_unlockPixels(e, bm); ok = true;
        }
    }
    if (e->ExceptionCheck()) { e->ExceptionDescribe(); e->ExceptionClear(); ok = false; }
    e->PopLocalFrame(nullptr); return ok;
}
static bool pn_open(Panel &p, XrSession s, AAssetManager *m)
{
    pn_load(p, m); XrSwapchainCreateInfo si{XR_TYPE_SWAPCHAIN_CREATE_INFO, nullptr, 0, XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_SAMPLED_BIT, GL_SRGB8_ALPHA8, 1, PN_W, PN_H, 1, 1, 1};
    if (XR_FAILED(xrCreateSwapchain(s, &si, &p.sc))) return false;
    uint32_t n = 0; xrEnumerateSwapchainImages(p.sc, 0, &n, nullptr); p.im.assign(n, {XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_ES_KHR}); return p.ok = XR_SUCCEEDED(xrEnumerateSwapchainImages(p.sc, n, &n, (XrSwapchainImageBaseHeader *)p.im.data()));
}
// Deja lista la capa del panel. state: ver pn_wait. false: no se pudo, se usa el cuadro de color.
static bool pn_layer(Panel &p, JNIEnv *e, int state, const float *hq, XrVector3f head, XrSpace sp, XrCompositionLayerQuad &q, const Menu *mn = nullptr, Tester *te = nullptr, uint64_t t = 0, const char *note = nullptr)
{
    const int TK = 1 << 30; int key = note ? TK + 9 + (int)strlen(note) : te ? te->due(t) || p.shown < TK || p.shown > TK + 1 ? TK + (p.shown == TK) : p.shown : mn ? 1000 + mn->key() : p.page == 1 ? -1 - state : p.page; if (!p.ok) return false;
    if (key != p.shown) {
        if (!pn_draw(e, p, p.page, state, mn, te, note)) { p.ok = false; LOG("panel: Android no pudo dibujar el texto"); return false; }
        uint32_t i = 0; XrSwapchainImageWaitInfo wi{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO, nullptr, 100000000}; if (XR_FAILED(xrAcquireSwapchainImage(p.sc, nullptr, &i)) || xrWaitSwapchainImage(p.sc, &wi) != XR_SUCCESS) { p.ok = false; return false; }
        glBindTexture(GL_TEXTURE_2D, p.im[i].image); glPixelStorei(GL_UNPACK_ROW_LENGTH, 0); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, PN_W, PN_H, GL_RGBA, GL_UNSIGNED_BYTE, p.px.data()); glBindTexture(GL_TEXTURE_2D, 0); xrReleaseSwapchainImage(p.sc, nullptr); p.shown = key;
    }
    if (note) {                                                     // tira pequena arriba, que va con la cabeza (sp: espacio de la vista). No tapa la mira ni pide nada
        q = {XR_TYPE_COMPOSITION_LAYER_QUAD}; q.layerFlags = XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT; q.space = sp; q.eyeVisibility = XR_EYE_VISIBILITY_BOTH; q.subImage = {p.sc, {{0, PN_H - 170}, {PN_W, 170}}, 0}; q.pose.orientation = {0, 0, 0, 1}; q.pose.position = {0, .55f, -2}; q.size = {1.2f, 1.2f * 170 / PN_W}; return true;
    }
    if (!p.placed) {                                                // delante de donde se mira, derecho y quieto
        float y = atan2f(2 * (hq[3] * hq[1] + hq[0] * hq[2]), 1 - 2 * (hq[0] * hq[0] + hq[1] * hq[1])); p.at.orientation = {0, sinf(y / 2), 0, cosf(y / 2)};
        p.at.position = {head.x - 2 * sinf(y), head.y, head.z - 2 * cosf(y)}; p.placed = true;
    }
    q = {XR_TYPE_COMPOSITION_LAYER_QUAD}; q.layerFlags = XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT; q.space = sp; q.eyeVisibility = XR_EYE_VISIBILITY_BOTH; q.subImage = {p.sc, {{0, 0}, {PN_W, PN_H}}, 0}; q.pose = p.at; q.size = {1.8f, 1.8f * PN_H / PN_W}; return true;
}
