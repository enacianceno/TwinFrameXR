// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// pantallas.h: presentacion, espera y "Acerca de". Un panel fijo delante, dibujado por el propio Android (Canvas) solo cuando cambia.
// Con imagen del juego no se entrega: durante la partida no hay nada en pantalla ni trabajo de la GPU.
#pragma once
#include <android/asset_manager.h>
#include <android/bitmap.h>
#include <string>
#include <map>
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
static bool pn_draw(JNIEnv *e, Panel &p, int page, int state)       // al recuerdo p.px, de abajo arriba como lo quiere OpenGL
{
    const uint32_t CY = pn_color(p, "color1", 0xff22e0ff), VI = pn_color(p, "color2", 0xff9b5cff), WH = 0xfff2f6ff, GR = 0xff9aa6bd; auto &k = p.k; bool ok = false;
    if (e->PushLocalFrame(256)) { e->ExceptionClear(); return false; }
    jclass bc = e->FindClass("android/graphics/Bitmap"), cc = e->FindClass("android/graphics/Canvas"); jobject bm = e->CallStaticObjectMethod(bc, e->GetStaticMethodID(bc, "createBitmap", "(IILandroid/graphics/Bitmap$Config;)Landroid/graphics/Bitmap;"), PN_W, PN_H, pn_static(e, "android/graphics/Bitmap$Config", "ARGB_8888", "Landroid/graphics/Bitmap$Config;"));
    if (bm && !e->ExceptionCheck()) {
        Pen g{e, e->NewObject(cc, e->GetMethodID(cc, "<init>", "(Landroid/graphics/Bitmap;)V"), bm)}; e->CallVoidMethod(g.cv, e->GetMethodID(cc, "drawColor", "(I)V"), (jint)0xff0b111d);
        if (page == 0) {
            pn_logo(g, 700, 80, .9f, CY, VI); pn_name(g, k["nombre"], 700, 460, 92, WH, VI); pn_text(g, "by " + k["firma"], 100, 485, 1200, 40, GR);
            pn_text(g, k["lema"], 100, 575, 1200, 46, CY); pn_text(g, k["desarrollo"], 100, 680, 1200, 32, GR); pn_text(g, k["proyecto"], 100, 730, 1200, 32, GR); pn_text(g, k["aviso"], 100, 795, 1200, 30, GR);
        } else if (page == 1) {
            pn_logo(g, 700, 50, .55f, CY, VI); pn_name(g, k["nombre"], 700, 300, 70, WH, VI); pn_text(g, "by " + k["firma"], 100, 318, 1200, 34, GR);
            pn_text(g, state == 2 ? "Falta la dirección de la PS4 (ip.txt)" : state ? "PS4 conectada. Esperando la imagen del juego" : "Esperando a la PS4", 100, 410, 1200, 58, state == 2 ? 0xffff6b6b : state ? CY : WH);
            pn_text(g, "Con imagen: B o Y, nitidez; A o X, realce; apretar un joystick, centrar la vista.\nB o Y durante 1 segundo: silenciar la TV. A o X, 2 segundos: salir de la VR.", 100, 550, 1200, 38, GR); pn_text(g, "B o Y: Acerca de", 100, 720, 1200, 40, VI); pn_text(g, k["aviso"], 100, 815, 1200, 30, GR);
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
// Deja lista la capa del panel. state: 0 sin senal, 1 con senal y sin imagen, 2 sin direccion. false: no se pudo, se usa el cuadro de color.
static bool pn_layer(Panel &p, JNIEnv *e, int state, const float *hq, XrVector3f head, XrSpace sp, XrCompositionLayerQuad &q)
{
    int key = p.page == 1 ? -1 - state : p.page; if (!p.ok) return false;
    if (key != p.shown) {
        if (!pn_draw(e, p, p.page, state)) { p.ok = false; LOG("panel: Android no pudo dibujar el texto"); return false; }
        uint32_t i = 0; XrSwapchainImageWaitInfo wi{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO, nullptr, 100000000}; if (XR_FAILED(xrAcquireSwapchainImage(p.sc, nullptr, &i)) || xrWaitSwapchainImage(p.sc, &wi) != XR_SUCCESS) { p.ok = false; return false; }
        glBindTexture(GL_TEXTURE_2D, p.im[i].image); glPixelStorei(GL_UNPACK_ROW_LENGTH, 0); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, PN_W, PN_H, GL_RGBA, GL_UNSIGNED_BYTE, p.px.data()); glBindTexture(GL_TEXTURE_2D, 0); xrReleaseSwapchainImage(p.sc, nullptr); p.shown = key;
    }
    if (!p.placed) {                                                // delante de donde se mira, derecho y quieto
        float y = atan2f(2 * (hq[3] * hq[1] + hq[0] * hq[2]), 1 - 2 * (hq[0] * hq[0] + hq[1] * hq[1])); p.at.orientation = {0, sinf(y / 2), 0, cosf(y / 2)};
        p.at.position = {head.x - 2 * sinf(y), head.y, head.z - 2 * cosf(y)}; p.placed = true;
    }
    q = {XR_TYPE_COMPOSITION_LAYER_QUAD}; q.space = sp; q.eyeVisibility = XR_EYE_VISIBILITY_BOTH; q.subImage = {p.sc, {{0, 0}, {PN_W, PN_H}}, 0}; q.pose = p.at; q.size = {1.8f, 1.8f * PN_H / PN_W}; return true;
}
