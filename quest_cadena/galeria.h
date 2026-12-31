// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// galeria.h: las portadas flotando en la sala (v1.42). Se dibujan en la capa normal de la app, con fondo transparente para que se vea la habitacion.
#pragma once
#include "portadas.h"
// --- dibujo ---
static const char *GV = "#version 320 es\nuniform mat4 M;uniform vec4 b;out vec2 p,t;void main(){vec2 c=vec2(gl_VertexID&1,gl_VertexID>>1);t=c;p=mix(b.xy,b.zw,c);gl_Position=M*vec4(p,0,1);}";
// Salida con el color ya multiplicado por la transparencia. m: 0 portada, 1 texto, 2 rayo, 3 punto. a: transparencia. h: medio lado. e: cuanto se apunta.
static const char *GF = "#version 320 es\nprecision highp float;uniform sampler2D s;uniform int m;uniform float a,h,e;uniform vec3 c0,c1;in vec2 p,t;out vec4 o;"
    "void main(){if(m==1){o=texture(s,vec2(t.x,1.-t.y))*a;return;}if(m==2){float k=(1.-abs(t.x*2.-1.))*smoothstep(0.,.08,t.y)*mix(.9,.25,t.y)*a;o=vec4(mix(c0,c1,t.y)*k,k);return;}"
    "if(m==3){float r=length(t*2.-1.),w=fwidth(r),k=(1.-smoothstep(1.-w*2.,1.,r))*a;o=vec4(mix(vec3(1),c0,smoothstep(.45,.6,r))*k,k);return;}"
    "float r=h*.13;vec2 q=abs(p)-h+r;float d=length(max(q,0.))+min(max(q.x,q.y),0.)-r,w=fwidth(d)+1e-5,in_=1.-smoothstep(-w,w,d);vec3 g=mix(c0,c1,clamp((p.x-p.y)/h*.25+.5,0.,1.));"
    "vec4 f=texture(s,vec2(p.x,-p.y)/h*.5+.5);vec3 c=f.rgb+(1.-f.a)*mix(vec3(.01,.02,.04),g*.25,t.y);float l=1.-smoothstep(.004,.004+w*1.5,abs(d+.004)),k=exp(-max(d,0.)*mix(60.,22.,e))*mix(.18,.75,e)*(1.-in_);"
    "k*=1.-smoothstep(h*.2,h*.3,d);c=mix(c,g,l*mix(.35,1.,e));o=vec4(c*in_+g*k,in_+k*.7)*a;}";
struct GalGl { GLuint prog = 0, tex[LZ_N] = {}, name[LZ_N] = {}, line = 0, none = 0, quit = 0, two = 0; std::string sq, s2; GLint M, b, m, a, h, e, c0, c1; std::string said; bool ok = false; float in = 0; };
static GLuint gg_tex(GLsizei w, GLsizei h, const void *px)
{
    GLuint t; GLint lv = 1; for (int k = std::max(w, h); k > 1; k >>= 1) lv++; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glTexStorage2D(GL_TEXTURE_2D, lv, GL_SRGB8_ALPHA8, w, h); glPixelStorei(GL_UNPACK_ROW_LENGTH, 0); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px); glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); glBindTexture(GL_TEXTURE_2D, 0); return t;
}
static GLuint gg_from(JNIEnv *e, jobject bm)          // de un dibujo de Android a la GPU
{
    AndroidBitmapInfo i{}; void *a = nullptr; if (!bm || AndroidBitmap_getInfo(e, bm, &i) || i.format != ANDROID_BITMAP_FORMAT_RGBA_8888 || !i.width || i.width > 2048 || i.height > 2048 || AndroidBitmap_lockPixels(e, bm, &a)) return 0;
    std::vector<uint8_t> px((size_t)i.width * i.height * 4); for (uint32_t y = 0; y < i.height; y++) memcpy(&px[(size_t)y * i.width * 4], (uint8_t *)a + y * i.stride, i.width * 4); AndroidBitmap_unlockPixels(e, bm); return gg_tex((GLsizei)i.width, (GLsizei)i.height, px.data());
}
static GLuint gg_png(JNIEnv *e, const std::vector<uint8_t> &b)
{
    if (e->PushLocalFrame(32)) { e->ExceptionClear(); return 0; }
    GLuint t = 0; jbyteArray j = e->NewByteArray((jsize)b.size()); jclass c = e->FindClass("android/graphics/BitmapFactory");
    if (j && c) { e->SetByteArrayRegion(j, 0, (jsize)b.size(), (const jbyte *)b.data()); jobject bm = e->CallStaticObjectMethod(c, e->GetStaticMethodID(c, "decodeByteArray", "([BII)Landroid/graphics/Bitmap;"), j, 0, (jint)b.size()); if (!e->ExceptionCheck()) t = gg_from(e, bm); }
    if (e->ExceptionCheck()) e->ExceptionClear(); e->PopLocalFrame(nullptr); return t;
}
#define GL_W 1024
#define GL_H 224
static GLuint gg_text(JNIEnv *e, const std::string &big, const std::string &small_, uint32_t color)      // texto sobre una placa oscura, para que se lea con cualquier habitacion detras
{
    if (e->PushLocalFrame(256)) { e->ExceptionClear(); return 0; }
    GLuint t = 0; jclass bc = e->FindClass("android/graphics/Bitmap"), cc = e->FindClass("android/graphics/Canvas");
    jobject bm = e->CallStaticObjectMethod(bc, e->GetStaticMethodID(bc, "createBitmap", "(IILandroid/graphics/Bitmap$Config;)Landroid/graphics/Bitmap;"), GL_W, GL_H, pn_static(e, "android/graphics/Bitmap$Config", "ARGB_8888", "Landroid/graphics/Bitmap$Config;"));
    if (bm && !e->ExceptionCheck()) {
        Pen g{e, e->NewObject(cc, e->GetMethodID(cc, "<init>", "(Landroid/graphics/Bitmap;)V"), bm)}; const bool two = !small_.empty();
        pn_round(g, 6, two ? 6 : 44, GL_W - 6, two ? GL_H - 6 : 180, 46, 0, 0xe00b111d); pn_text(g, big, 30, two ? 24 : 70, GL_W - 60, two ? 60 : 64, color, true); if (two) pn_text(g, small_, 30, 118, GL_W - 60, 42, 0xfff2f6ff);
        if (!e->ExceptionCheck()) t = gg_from(e, bm);
    }
    if (e->ExceptionCheck()) e->ExceptionClear(); e->PopLocalFrame(nullptr); return t;
}
static void gg_open(GalGl &g)
{
    auto sh = [](GLenum k, const char *s) { GLuint x = glCreateShader(k); glShaderSource(x, 1, &s, nullptr); glCompileShader(x); GLint ok; glGetShaderiv(x, GL_COMPILE_STATUS, &ok); if (!ok) { char l[512]; glGetShaderInfoLog(x, 512, nullptr, l); LOG("SHADER portadas %s", l); } return x; };
    g.prog = glCreateProgram(); glAttachShader(g.prog, sh(GL_VERTEX_SHADER, GV)); glAttachShader(g.prog, sh(GL_FRAGMENT_SHADER, GF)); glLinkProgram(g.prog); GLint ok = 0; glGetProgramiv(g.prog, GL_LINK_STATUS, &ok); g.ok = ok;
    auto u = [&](const char *n) { return glGetUniformLocation(g.prog, n); }; g.M = u("M"); g.b = u("b"); g.m = u("m"); g.a = u("a"); g.h = u("h"); g.e = u("e"); g.c0 = u("c0"); g.c1 = u("c1"); const uint32_t z = 0; g.none = gg_tex(1, 1, &z);
}
static void gg_load(GalGl &g, JNIEnv *e)               // una portada nueva por refresco, como mucho
{
    int k = -1; std::vector<uint8_t> b; pthread_mutex_lock(&g_cv.mx); for (int i = 0; i < LZ_N && k < 0; i++) if (g_cv.fresh >> i & 1) { k = i; b.swap(g_cv.png[i]); g_cv.fresh &= ~(1u << i); } pthread_mutex_unlock(&g_cv.mx);
    if (k >= 0) { const GLuint t = gg_png(e, b); if (t) { if (g.tex[k]) glDeleteTextures(1, &g.tex[k]); g.tex[k] = t; } LOG("portada %s: %s", lz_games[k].title, t ? "lista" : "no se pudo leer"); }
}
static void gg_say(GalGl &g, JNIEnv *e, const char *t, bool bad)
{
    std::string s = t; if (s == g.said) return; const size_t k = s.find('\n'); const GLuint n = gg_text(e, s.substr(0, k), k == std::string::npos ? "" : s.substr(k + 1), bad ? 0xffffb36b : 0xff22e0ff); g.said = s; if (g.line) glDeleteTextures(1, &g.line); g.line = n;
}
static void gg_btn(GLuint &t, std::string &was, JNIEnv *e, const char *s, bool red) { if (was == s && t) return; const GLuint n = gg_text(e, s, "", red ? 0xffff8f8f : 0xfff2f6ff); if (t) glDeleteTextures(1, &t); t = n; was = s; }
typedef float M4[16];                                   // por columnas
static void m_mul(const float *a, const float *b, float *o) { for (int c = 0; c < 4; c++) for (int r = 0; r < 4; r++) { float v = 0; for (int k = 0; k < 4; k++) v += a[k * 4 + r] * b[c * 4 + k]; o[c * 4 + r] = v; } }
static void m_pose(const float *q, const float *p, float *o)
{ const float x = q[0], y = q[1], z = q[2], w = q[3]; const float m[16] = { 1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w), 0, 2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w), 0, 2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y), 0, p[0], p[1], p[2], 1 }; memcpy(o, m, sizeof m); }
static void m_eye(const float *tn, const float *q, const float *p, float *o)      // tn: tangentes izquierda, derecha, abajo, arriba
{
    const float n = .05f, W = tn[1] - tn[0], H = tn[3] - tn[2]; const float P[16] = { 2 / W, 0, 0, 0, 0, 2 / H, 0, 0, (tn[1] + tn[0]) / W, (tn[3] + tn[2]) / H, -1, -1, 0, 0, -2 * n, 0 }; float V[16], T[16]; m_pose(q, p, T);
    for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) V[c * 4 + r] = T[r * 4 + c]; V[3] = V[7] = V[11] = 0; V[15] = 1; for (int r = 0; r < 3; r++) V[12 + r] = -(T[r * 4] * p[0] + T[r * 4 + 1] * p[1] + T[r * 4 + 2] * p[2]); m_mul(P, V, o);
}
static void gg_draw(const GalGl &g, const Gallery &G, const float *tn, const float *eq, const float *ep, double sec, bool dim, int busy, int run = -1)      // busy: el juego que se esta abriendo, o -1. run: el que sigue abierto tras la VR, o -1
{
    float E[16], A[16], VA[16]; m_eye(tn, eq, ep, E); m_pose(G.q, G.pos, A); m_mul(E, A, VA); glUseProgram(g.prog); glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA); glActiveTexture(GL_TEXTURE0); glUniform3f(g.c0, .016f, .745f, 1.f); glUniform3f(g.c1, .328f, .107f, 1.f);
    auto quad = [&](const float *m, float x0, float y0, float x1, float y1, int mode, GLuint t, float a) { float F[16]; m_mul(VA, m, F); glUniformMatrix4fv(g.M, 1, GL_FALSE, F); glUniform4f(g.b, x0, y0, x1, y1); glUniform1i(g.m, mode); glUniform1f(g.a, a * g.in); glBindTexture(GL_TEXTURE_2D, t); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); };
    for (int pass = 0; pass < 2; pass++) for (int k = 0; k < G.n; k++) if ((k == G.focus) == (pass == 1)) {      // la elegida, la ultima: por delante
        const int i = G.idx[k]; const float a = G.ang(k), u = G.pop[k], r = G.R - .10f * u, y = G.LOW + .008f * (float)sin(sec * 1.1 + k * 1.7), q[4] = { 0, sinf(-a / 2), 0, cosf(a / 2) }, p[3] = { r * sinf(a), y, -r * cosf(a) }; float m[16]; m_pose(q, p, m);
        const float h = G.HALF * (1 + .08f * u), z = h * 1.3f, al = busy >= 0 ? busy == i ? 1.f : .25f : run >= 0 ? run == i ? 1.f : .3f : dim ? .55f : 1.f; glUniform1f(g.h, h); glUniform1f(g.e, busy == i ? .6f + .4f * (float)sin(sec * 5) : run == i ? .7f : u); quad(m, -z, -z, z, z, 0, g.tex[i] ? g.tex[i] : g.none, al);
        if (g.name[i]) { const float w = .27f; quad(m, -w, -h - .02f - w * 2 * GL_H / GL_W, w, -h - .02f, 1, g.name[i], al); }
    }
    for (int b = 0; b < G.nb; b++) if (const GLuint bt = b ? g.two : g.quit) { const float u = G.pop[G.n + b], q[4] = { 0, 0, 0, 1 }, p[3] = { 0, G.by(G.n + b), -G.R + .06f * u }, w = G.EX / 1012 * GL_W * (1 + .08f * u), h = G.EH / 68 * (GL_H / 2) * (1 + .08f * u); float m[16]; m_pose(q, p, m); quad(m, -w, -h, w, h, 1, bt, .72f + .28f * u); }
    if (g.line) { const float q[4] = { 0, 0, 0, 1 }, p[3] = { 0, G.LOW + .47f, -G.R }; float m[16]; m_pose(q, p, m); const float w = .52f; quad(m, -w, -w * GL_H / GL_W, w, w * GL_H / GL_W, 1, g.line, 1); }
    for (int h = 0; h < 2; h++) if (G.ray[h].on) {                             // cinta fina que siempre mira al ojo
        const Ray &r = G.ray[h]; float eye[3]; G.in(ep, true, eye); const float *d = r.d, v[3] = { eye[0] - r.o[0], eye[1] - r.o[1], eye[2] - r.o[2] }; float x[3] = { d[1] * v[2] - d[2] * v[1], d[2] * v[0] - d[0] * v[2], d[0] * v[1] - d[1] * v[0] }; const float n = sqrtf(x[0] * x[0] + x[1] * x[1] + x[2] * x[2]); if (n < 1e-4f) continue; for (float &c : x) c /= n;
        const float m[16] = { x[0], x[1], x[2], 0, d[0], d[1], d[2], 0, 0, 0, 1, 0, r.o[0], r.o[1], r.o[2], 1 }; float at[2] = {}, up = 0; const float len = r.hit >= 0 ? G.tip(r, at, &up) : .9f; quad(m, -.003f, .04f, .003f, len, 2, g.none, h == G.hand ? .9f : .35f);
        if (r.hit >= 0) { const float a = G.ang(r.hit), q[4] = { 0, sinf(-a / 2), 0, cosf(a / 2) }, R_ = G.R - up, p[3] = { R_ * sinf(a), r.hit >= G.n ? G.by(r.hit) : G.LOW, -R_ * cosf(a) }; float t[16]; m_pose(q, p, t); quad(t, at[0] - .012f, at[1] - .012f, at[0] + .012f, at[1] + .012f, 3, g.none, 1); }
    }
    glDisable(GL_BLEND);
}
static const char *gg_status(const Launch &l, bool late, char *s, size_t n, bool *bad)
{
    const char *g = l.game >= 0 ? lz_games[l.game].name : ""; *bad = false; const char *f = TX_G_JOIN;
    switch (l.st) { case GS_CHOOSE: f = TX_G_CHOOSE; break; case GS_OPENING: f = TX_G_OPENING; break; case GS_OPENED: f = TX_G_OPENED; break; case GS_BUSY: f = TX_G_BUSY; *bad = true; break; case GS_REFUSED: f = TX_G_REFUSED; *bad = true; break;
    case GS_SILENT: f = TX_G_SILENT; *bad = true; break; case GS_NEED: f = TX_G_NEED; *bad = true; break; default: if (late) { f = TX_G_NEED; *bad = true; } break; }      // al empezar se tarda un poco: no se pide nada hasta que de verdad no contesta
    snprintf(s, n, f, g); return s;
}
