// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// App de la Quest para la cadena minima (hito 1). Muestra cada ojo con el campo de vision que uso el juego y con la postura con que lo dibujo:
// el sistema de la Quest corrige el giro que haya habido desde entonces. Envia el giro de la cabeza a la PS4 en cada refresco.
// Solo habla con la direccion de la PS4 en la red local. Guarda medida.csv en su propia carpeta. Boton A o X, 2 segundos: salir de la VR del juego.
#include <android/log.h>
#include <android_native_app_glue.h>
#include <EGL/egl.h>
#include <GLES3/gl32.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <pthread.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
#define XR_USE_PLATFORM_ANDROID
#define XR_USE_GRAPHICS_API_OPENGL_ES
#include <jni.h>
#include "openxr.h"
#include "openxr_platform.h"
#include "receptor.h"
#include "giro.h"
#include "altavoz.h"
#include <aaudio/AAudio.h>
#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "PS4QuestVR", __VA_ARGS__)
#define XC(x) do { XrResult r_ = (x); if (XR_FAILED(r_)) LOG("ERROR %d en %s", (int)r_, #x); } while (0)
static uint64_t now_us() { timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000 + t.tv_nsec / 1000; }

// --- sonido ---
static Speaker g_sp; static std::atomic<bool> g_sp_dead{false}; static AAudioStream *g_au; static double g_sp_at = 0;
static aaudio_data_callback_result_t sp_cb(AAudioStream *s, void *, void *d, int32_t n)
{
    int64_t f = 0, ns = 0, now = (int64_t)now_us(), w = AAudioStream_getFramesWritten(s), at = now + (int64_t)AAudioStream_getBufferSizeInFrames(s) * 1000 / 48;
    if (AAudioStream_getTimestamp(s, CLOCK_MONOTONIC, &f, &ns) == AAUDIO_OK) { int64_t q = ns / 1000 + (w - f) * 1000 / 48; if (q > now - 20000 && q < now + 300000) at = q; }
    g_sp_at = g_sp_at == 0 || fabs((double)at - g_sp_at) > 30000 ? (double)at : g_sp_at + ((double)at - g_sp_at) * .1; g_sp.get((float *)d, n, (int64_t)g_sp_at); g_sp_at += n * 1000. / 48;
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}
static void sp_open()                              // poco retraso y sin exigir la salida en exclusiva; si falla, la app sigue sin sonido
{
    AAudioStreamBuilder *b = nullptr; if (AAudio_createStreamBuilder(&b) != AAUDIO_OK) return;
    AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY); AAudioStreamBuilder_setSampleRate(b, 48000); AAudioStreamBuilder_setChannelCount(b, 2); AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_FLOAT); AAudioStreamBuilder_setUsage(b, AAUDIO_USAGE_GAME);
    AAudioStreamBuilder_setDataCallback(b, sp_cb, nullptr); AAudioStreamBuilder_setErrorCallback(b, [](AAudioStream *, void *, aaudio_result_t e) { LOG("sonido: se corto (%d)", (int)e); g_sp_dead = true; }, nullptr);
    aaudio_result_t e = AAudioStreamBuilder_openStream(b, &g_au); AAudioStreamBuilder_delete(b); if (e != AAUDIO_OK) { g_au = nullptr; LOG("ERROR sonido %d", (int)e); return; }
    AAudioStream_setBufferSizeInFrames(g_au, AAudioStream_getFramesPerBurst(g_au) * 2); g_sp_at = 0; e = AAudioStream_requestStart(g_au); LOG("sonido: %d Hz, rafaga %d, memoria %d -> %d", AAudioStream_getSampleRate(g_au), AAudioStream_getFramesPerBurst(g_au), AAudioStream_getBufferSizeInFrames(g_au), (int)e);
}
static void sp_close() { if (g_au) { AAudioStream_requestStop(g_au); AAudioStream_close(g_au); g_au = nullptr; } }
// --- red ---
static rx_state g_rx; static rx_img *g_new, *g_draw, *g_tmp; static bool g_fresh; static pthread_mutex_t g_mx = PTHREAD_MUTEX_INITIALIZER;
static int g_sock = -1; static sockaddr_in g_ps4; static std::atomic<bool> g_run{true}; static std::atomic<uint64_t> g_last_rx{0};
static void *net_loop(void *)
{
    static uint8_t b[2048];
    while (g_run) {
        sockaddr_in a{}; socklen_t l = sizeof a; ssize_t n = recvfrom(g_sock, b, sizeof b, 0, (sockaddr *)&a, &l); uint64_t t = now_us();   // espera 2 ms como mucho
        if (n >= 0 && a.sin_addr.s_addr != g_ps4.sin_addr.s_addr) continue;
        if (n > 0 && g_sp.put(b, (int32_t)n, (int64_t)t)) { g_last_rx = t; continue; }
        pthread_mutex_lock(&g_mx);
        int k = n > 0 ? rx_packet(&g_rx, b, (int32_t)n, t, g_tmp) : 0;
        if (n > 0) g_last_rx = t;
        if (!k) k = rx_tick(&g_rx, t, g_tmp);
        if (k) { rx_img *x = g_new; g_new = g_tmp; g_tmp = x; g_fresh = true; }
        pthread_mutex_unlock(&g_mx);
    }
    return nullptr;
}
static bool net_open(const char *dir)
{
    // Sin ip.txt en la carpeta interna no se envia nada a nadie: no hay direccion por defecto.
    char ip[64] = "", p[512]; snprintf(p, sizeof p, "%s/ip.txt", dir ? dir : ""); if (FILE *f = fopen(p, "r")) { if (fscanf(f, "%63s", ip) != 1) ip[0] = 0; fclose(f); }
    LOG("destino: %s (%s)", ip[0] ? ip : "NINGUNO", p); if (!ip[0]) return false;
    g_ps4.sin_family = AF_INET; g_ps4.sin_port = htons(CAD_PORT); if (inet_pton(AF_INET, ip, &g_ps4.sin_addr) != 1) return false;
    g_sock = socket(AF_INET, SOCK_DGRAM, 0); if (g_sock < 0) return false;
    int big = 4 << 20; setsockopt(g_sock, SOL_SOCKET, SO_RCVBUF, &big, sizeof big); timeval tv{0, 2000}; setsockopt(g_sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    int tos = 0xB8; setsockopt(g_sock, IPPROTO_IP, IP_TOS, &tos, sizeof tos);      // prioridad de video en el WiFi, si se respeta
    pthread_t h; return pthread_create(&h, nullptr, net_loop, nullptr) == 0;
}
static void wifi_fast(android_app *app)            // WiFi en modo de poco retraso mientras la app esta abierta
{
    JNIEnv *e; app->activity->vm->AttachCurrentThread(&e, nullptr);
    jclass c = e->GetObjectClass(app->activity->clazz); jobject w = e->CallObjectMethod(app->activity->clazz, e->GetMethodID(c, "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;"), e->NewStringUTF("wifi"));
    if (e->ExceptionCheck() || !w) { e->ExceptionClear(); return; }
    jobject k = e->CallObjectMethod(w, e->GetMethodID(e->GetObjectClass(w), "createWifiLock", "(ILjava/lang/String;)Landroid/net/wifi/WifiManager$WifiLock;"), 4, e->NewStringUTF("ps4questvr"));
    if (e->ExceptionCheck() || !k) { e->ExceptionClear(); LOG("sin bloqueo de WiFi"); return; }
    e->CallVoidMethod(k, e->GetMethodID(e->GetObjectClass(k), "acquire", "()V")); if (e->ExceptionCheck()) e->ExceptionClear(); else LOG("WiFi de poco retraso: pedido"); e->NewGlobalRef(k);
}
// --- dibujo ---
static const char *VS = "#version 320 es\nuniform vec4 r;out vec2 v;void main(){vec2 p=vec2(gl_VertexID&1,gl_VertexID>>1);v=p;gl_Position=vec4(mix(r.xy,r.zw,p)*2.-1.,0,1);}";
static const char *FS = "#version 320 es\nprecision highp float;uniform sampler2D s;uniform vec4 k;uniform vec4 m;in vec2 v;out vec4 o;"
    "vec3 lin(vec3 c){return mix(c/12.92,pow((c+.055)/1.055,vec3(2.4)),step(.04045,c));}"
    "void main(){if(m.w>.5){vec2 g=abs(fract(v*12.)-.5);float a=step(.47,max(g.x,g.y));o=vec4(lin(m.rgb)*(.15+.6*a),1);}else o=vec4(lin(texture(s,min(v*k.xy,k.zw)).rgb)*m.r,1);}";
#define BIG \
    "vec3 big(vec2 u){vec2 z=vec2(textureSize(s,0)),q=u*z,b=floor(q-.5)+.5,f=q-b,n=1.-f,w0=.5*f*(-.5+f*(1.-.5*f))+n*n*n/12.,w1=.5+.5*f*f*(-2.5+1.5*f)+(4.-6.*f*f+3.*f*f*f)/12.,w2=.5*f*(.5+f*(2.-1.5*f))+(1.+3.*f+3.*f*f-3.*f*f*f)/12.,w3=.5*f*f*(-.5+.5*f)+f*f*f/12.,w=w1+w2;" \
    "vec2 A=(b-1.)/z,B=(b+w2/w)/z,C=(b+2.)/z;A=min(A,k.zw);B=min(B,k.zw);C=min(C,k.zw);" \
    "vec3 c=(texture(s,vec2(A.x,A.y)).rgb*w0.x+texture(s,vec2(B.x,A.y)).rgb*w.x+texture(s,vec2(C.x,A.y)).rgb*w3.x)*w0.y" \
    "+(texture(s,vec2(A.x,B.y)).rgb*w0.x+texture(s,vec2(B.x,B.y)).rgb*w.x+texture(s,vec2(C.x,B.y)).rgb*w3.x)*w.y" \
    "+(texture(s,vec2(A.x,C.y)).rgb*w0.x+texture(s,vec2(B.x,C.y)).rgb*w.x+texture(s,vec2(C.x,C.y)).rgb*w3.x)*w3.y;return clamp(c,0.,1.);}"
// La propia app coloca la imagen: para cada punto de la vista actual busca que punto de la imagen recibida le toca (solo giro).
// La capa se entrega con la postura normal del refresco, como cualquier juego. "g": rejilla de prueba dibujada aqui, sin imagen.
static const char *FW = "#version 320 es\nprecision highp float;uniform sampler2D s,s2;uniform vec4 f;uniform mat3 R;uniform vec4 uvk;uniform vec4 k,k2,z2;uniform vec4 g;uniform vec4 mk;uniform vec2 wh;uniform float sh;in vec2 v;out vec4 o;"
    "vec3 lin(vec3 c){return mix(c/12.92,pow((c+.055)/1.055,vec3(2.4)),step(.04045,c));}"
    // Realce (A o X lo quita y lo pone). big: ampliacion suave de la vista completa (mitad Catmull-Rom, mitad B-spline, 9 lecturas; elegida por medida: misma fidelidad que la bilineal, sin sus rombos). fin: enfoque del centro segun
    // los 4 vecinos y sin salirse de sus valores, para no crear halos ni puntos que no existen. No inventa detalle: ni redes ni memoria de imagenes anteriores.
    BIG
    "vec3 fin(vec2 u){vec2 e=1./vec2(textureSize(s2,0));vec3 c=texture(s2,min(u,k2.zw)).rgb,l=texture(s2,min(u-vec2(e.x,0),k2.zw)).rgb,r=texture(s2,min(u+vec2(e.x,0),k2.zw)).rgb,"
    "a=texture(s2,min(u-vec2(0,e.y),k2.zw)).rgb,b=texture(s2,min(u+vec2(0,e.y),k2.zw)).rgb,m=min(c,min(min(l,r),min(a,b))),M=max(c,max(max(l,r),max(a,b)));"
    "return clamp(c+(4.*c-l-r-a-b)*.12,m,M);}"
    // Fuera del circulo que dibuja el juego no hay imagen: se prolonga el borde, suavizado y cada vez mas oscuro, en vez de negro de golpe.
    "vec3 rim(vec2 r,float R){vec3 c=vec3(0);float a=atan(r.y,r.x);for(int i=-3;i<=3;i++){float b=a+float(i)*.035;c+=texture(s,min((uvk.zw+vec2(cos(b),sin(b))*R/wh)*k.xy,k.zw)).rgb;}return c/7.*mix(1.,.25,smoothstep(0.,.35,(length(r)-R)/wh.y));}"
    "void main(){vec3 d=R*vec3(mix(f.x,f.y,v.x),mix(f.z,f.w,v.y),-1.);vec3 c=vec3(0);"
    "if(g.x>.5){float a=degrees(atan(d.x,-d.z)),b=degrees(atan(d.y,length(d.xz)));vec2 q=abs(fract(vec2(a,b)/10.+.5)-.5)*10.;vec2 id=floor(vec2(a,b)/10.);c=vec3(fract(id.x*.37+id.y*.21),fract(id.x*.61+.3),fract(id.y*.43+.5))*.5;if(min(q.x*cos(radians(b)),q.y)<.4)c=vec3(1);}"
    "else if(d.z<-.05){vec2 p=vec2(d.x,-d.y)/-d.z*uvk.xy+uvk.zw;vec2 e=(p-uvk.zw)*wh;float Q=min(wh.y*.5,wh.x*min(uvk.z,1.-uvk.z))-14.;if(length(e)>wh.y*.5-14.||p.x<0.||p.x>1.)c=rim(e,Q);else if(p.x>=0.&&p.x<=1.&&p.y>=0.&&p.y<=1.){vec2 w=(p-z2.xy)/z2.zw;"
    "if(sh>.5){vec2 j=min(w,1.-w)*z2.zw*wh;float a=z2.z>0.?smoothstep(2.,26.,min(j.x,j.y)):0.;c=a<1.?big(p*k.xy):vec3(0);if(a>0.)c=mix(c,fin(w*k2.xy),a);}"
    "else if(z2.z>0.&&w.x>=0.&&w.x<=1.&&w.y>=0.&&w.y<=1.)c=texture(s2,min(w*k2.xy,k2.zw)).rgb;else c=texture(s,min(p*k.xy,k.zw)).rgb;}}"
    "vec2 e=abs(v-vec2(.5,.62));if(mk.a>.5&&max(e.x,e.y)<.02)c=mk.rgb;o=vec4(lin(c),1);}";
// Pantalla plana de las cargas: se amplia suave a un lienzo propio, que la Quest coloca como una pantalla quieta delante.
static const char *FP = "#version 320 es\nprecision highp float;uniform sampler2D s;uniform vec4 k;uniform float sh;in vec2 v;out vec4 o;vec3 lin(vec3 c){return mix(c/12.92,pow((c+.055)/1.055,vec3(2.4)),step(.04045,c));}"
    BIG "void main(){o=vec4(lin(sh>.5?big(v*k.xy):texture(s,min(v*k.xy,k.zw)).rgb),1);}";
static GLuint g_flat; static GLint f_r, f_k, f_sh;
static GLuint g_warp; static GLint w_f, w_R, w_uv, w_k, w_k2, w_z2, w_g, w_mk, w_wh, w_sh; static bool g_sharp = true;
static GLuint g_prog, g_fbo, g_tex[2][2]; static GLint u_r, u_k, u_m;
static void gl_init()
{
    auto sh = [](GLenum k, const char *s) { GLuint x = glCreateShader(k); glShaderSource(x, 1, &s, nullptr); glCompileShader(x); GLint ok; glGetShaderiv(x, GL_COMPILE_STATUS, &ok); if (!ok) { char l[512]; glGetShaderInfoLog(x, 512, nullptr, l); LOG("SHADER %s", l); } return x; };
    g_prog = glCreateProgram(); glAttachShader(g_prog, sh(GL_VERTEX_SHADER, VS)); glAttachShader(g_prog, sh(GL_FRAGMENT_SHADER, FS)); glLinkProgram(g_prog);
    u_r = glGetUniformLocation(g_prog, "r"); u_k = glGetUniformLocation(g_prog, "k"); u_m = glGetUniformLocation(g_prog, "m");
    g_warp = glCreateProgram(); glAttachShader(g_warp, sh(GL_VERTEX_SHADER, VS)); glAttachShader(g_warp, sh(GL_FRAGMENT_SHADER, FW)); glLinkProgram(g_warp); glUseProgram(g_warp);
    glUniform1i(glGetUniformLocation(g_warp, "s"), 0); glUniform1i(glGetUniformLocation(g_warp, "s2"), 1); glUniform4f(glGetUniformLocation(g_warp, "r"), 0, 0, 1, 1);
    w_f = glGetUniformLocation(g_warp, "f"); w_R = glGetUniformLocation(g_warp, "R"); w_uv = glGetUniformLocation(g_warp, "uvk"); w_k = glGetUniformLocation(g_warp, "k"); w_k2 = glGetUniformLocation(g_warp, "k2"); w_z2 = glGetUniformLocation(g_warp, "z2"); w_g = glGetUniformLocation(g_warp, "g"); w_wh = glGetUniformLocation(g_warp, "wh"); w_mk = glGetUniformLocation(g_warp, "mk"); w_sh = glGetUniformLocation(g_warp, "sh");
    g_flat = glCreateProgram(); glAttachShader(g_flat, sh(GL_VERTEX_SHADER, VS)); glAttachShader(g_flat, sh(GL_FRAGMENT_SHADER, FP)); glLinkProgram(g_flat); f_r = glGetUniformLocation(g_flat, "r"); f_k = glGetUniformLocation(g_flat, "k"); f_sh = glGetUniformLocation(g_flat, "sh");
    glGenFramebuffers(1, &g_fbo); glGenTextures(4, &g_tex[0][0]); GLuint va; glGenVertexArrays(1, &va); glBindVertexArray(va);
    for (int i = 0; i < 4; i++) { glBindTexture(GL_TEXTURE_2D, g_tex[i / 2][i % 2]); glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, RX_W, RX_H); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); }
}
// La imagen de la PS4 empieza por arriba y OpenGL por abajo: el rectangulo va invertido en vertical.
static void draw_zone(const rx_img *f, int e, int z)
{
    const cad_zone *q = &f->g.z[z]; float W = f->w, H = f->h, x0 = q->x0 / W, x1 = (q->x0 + q->nx * q->step) / W, y0 = q->y0 / H, y1 = (q->y0 + q->ny * q->step) / H;
    glBindTexture(GL_TEXTURE_2D, g_tex[e][z]); glUniform4f(u_r, x0, 1.f - y0, x1, 1.f - y1); glUniform4f(u_k, (float)q->nx / RX_W, (float)q->ny / RX_H, (q->nx - .5f) / RX_W, (q->ny - .5f) / RX_H); glUniform4f(u_m, 1, 0, 0, 0); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}
// f: tangentes izquierda, derecha, abajo, arriba. m: giro de la vista (columnas) ya pasado al sistema de la imagen.
static void draw_warp(const rx_img *f, int e, const float *tan4, const float *qi, const float *qv, const float *uv, bool grid, const float *mk)
{
    float a[4] = { -qi[0], -qi[1], -qi[2], qi[3] }, b[4] = { qv[0], qv[1], qv[2], qv[3] }, q[4] = {
        a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0],
        a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2] };
    float x = q[0], y = q[1], z = q[2], w = q[3], M[9] = { 1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w), 2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w), 2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y) };
    glUseProgram(g_warp); glUniform4fv(w_f, 1, tan4); glUniformMatrix3fv(w_R, 1, GL_FALSE, M); glUniform4f(w_uv, uv[0], uv[1], uv[2], uv[3]); glUniform2f(w_wh, f->w ? (float)f->w : 1152.f, f->h ? (float)f->h : 1296.f); glUniform4f(w_g, grid, 0, 0, 0); glUniform4fv(w_mk, 1, mk); glUniform1f(w_sh, g_sharp ? 1.f : 0.f);
    if (!grid) {
        const cad_zone *c = &f->g.z[0], *c2 = &f->g.z[1]; glUniform4f(w_k, (float)c->nx / RX_W, (float)c->ny / RX_H, (c->nx - .5f) / RX_W, (c->ny - .5f) / RX_H);
        if (f->g.nz > 1) { glUniform4f(w_k2, (float)c2->nx / RX_W, (float)c2->ny / RX_H, (c2->nx - .5f) / RX_W, (c2->ny - .5f) / RX_H); glUniform4f(w_z2, (float)c2->x0 / f->w, (float)c2->y0 / f->h, (float)c2->nx * c2->step / f->w, (float)c2->ny * c2->step / f->h); } else glUniform4f(w_z2, 0, 0, 0, 0);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, g_tex[e][1]); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, g_tex[e][0]);
    }
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}
// Prediccion del giro mas alla de lo que da la Quest: velocidad de las ultimas posturas y parte de la aceleracion. Elegida con giros reales
// grabados (diag1 y diag2): a 100 ms el error al girar deprisa baja de 14 a 3,7 grados (5 % peor). h: posturas a refrescos seguidos, la 0 es la ultima.
static void q_vel(const float *a, const float *b, float ms, float *v)   // de b a a, radianes por ms, ejes del mundo
{ float i[4] = { -b[0], -b[1], -b[2], b[3] }, d[4]; q_mul(a, i, d); float s = d[3] < 0 ? -1.f : 1.f, n = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]), k = n > 1e-7f ? 2 * atan2f(n, s * d[3]) / n : 2.f; for (int j = 0; j < 3; j++) v[j] = s * d[j] * k / ms; }
static void q_ahead(const float h[5][4], float dt, float ms, float *o)
{
    float v[3], u[3], w[3], n = 0; q_vel(h[0], h[2], 2 * dt, v); q_vel(h[2], h[4], 2 * dt, u);
    for (int j = 0; j < 3; j++) { w[j] = v[j] * ms * .9f + (v[j] - u[j]) / (2 * dt) * ms * ms * .15f; n += w[j] * w[j]; }
    n = sqrtf(n); if (n > 1.2f) { for (float &x : w) x *= 1.2f / n; n = 1.2f; }                    // 70 grados como mucho
    float s = n > 1e-6f ? sinf(n / 2) / n : .5f, d[4] = { w[0] * s, w[1] * s, w[2] * s, cosf(n / 2) }; q_mul(d, h[0], o);
}
static XrVector3f turn(const float *q, float x)     // x metros a la derecha, girado por q
{ return { x * (1 - 2 * (q[1] * q[1] + q[2] * q[2])), x * 2 * (q[0] * q[1] + q[2] * q[3]), x * 2 * (q[0] * q[2] - q[1] * q[3]) }; }

#include "pantallas.h"
#define FL_W 1280
#define FL_H 720
struct Flat { XrSwapchain sc{}; std::vector<XrSwapchainImageOpenGLESKHR> im; bool ok = false, placed = false, full = false; XrPosef at{{0, 0, 0, 1}, {0, 0, -2.6f}}; };
static void fl_open(Flat &p, XrSession s)
{
    XrSwapchainCreateInfo si{XR_TYPE_SWAPCHAIN_CREATE_INFO, nullptr, 0, XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_SAMPLED_BIT, GL_SRGB8_ALPHA8, 1, FL_W, FL_H, 1, 1, 1}; if (XR_FAILED(xrCreateSwapchain(s, &si, &p.sc))) return;
    uint32_t n = 0; xrEnumerateSwapchainImages(p.sc, 0, &n, nullptr); p.im.assign(n, {XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_ES_KHR}); p.ok = XR_SUCCEEDED(xrEnumerateSwapchainImages(p.sc, n, &n, (XrSwapchainImageBaseHeader *)p.im.data()));
}
static void fl_draw(Flat &p, const rx_img *f)
{
    uint32_t i = 0; XrSwapchainImageWaitInfo wi{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO, nullptr, 100000000}; if (XR_FAILED(xrAcquireSwapchainImage(p.sc, nullptr, &i))) { p.ok = false; return; }
    if (xrWaitSwapchainImage(p.sc, &wi) != XR_SUCCESS) { p.ok = false; return; }
    const cad_zone *q = &f->g.z[0]; glBindFramebuffer(GL_FRAMEBUFFER, g_fbo); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, p.im[i].image, 0); glViewport(0, 0, FL_W, FL_H); glDisable(GL_CULL_FACE); glDisable(GL_BLEND); glDisable(GL_DEPTH_TEST); glDisable(GL_SCISSOR_TEST);
    glUseProgram(g_flat); glUniform4f(f_r, 0, 1, 1, 0); glUniform4f(f_k, (float)q->nx / RX_W, (float)q->ny / RX_H, (q->nx - .5f) / RX_W, (q->ny - .5f) / RX_H); glUniform1f(f_sh, g_sharp ? 1.f : 0.f); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, g_tex[0][0]); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    XC(xrReleaseSwapchainImage(p.sc, nullptr)); p.full = true;
}
static void fl_layer(Flat &p, const rx_img *f, const float *hq, XrVector3f head, XrSpace sp, XrCompositionLayerQuad &q)      // derecha y quieta delante de donde se miraba al empezar la carga
{
    if (!p.placed) { float y[4]; q_side(hq, y); float s = 2 * y[1] * y[3], c = 1 - 2 * y[1] * y[1]; p.at.orientation = { 0, y[1], 0, y[3] }; p.at.position = { head.x - 2.6f * s, head.y, head.z - 2.6f * c }; p.placed = true; }
    q = {XR_TYPE_COMPOSITION_LAYER_QUAD}; q.space = sp; q.eyeVisibility = XR_EYE_VISIBILITY_BOTH; q.subImage = {p.sc, {{0, 0}, {FL_W, FL_H}}, 0}; q.pose = p.at; q.size = {3.2f, 3.2f * f->h / f->w};
}
struct Xr { XrInstance in{}; XrSystemId sys{}; XrSession s{}; XrSpace local{}, view{}; XrSwapchain sc[2]{}; std::vector<XrSwapchainImageOpenGLESKHR> im[2]; int w = 1152, h = 1296, W = 1152, H = 1296; bool on = false, focus = false; XrActionSet as{}; XrAction exit{}, lvl{}; XrAction mid{}; bool ready = false, over = false; XrTime moved = 0; };
static bool xr_init(android_app *app, Xr &x, EGLDisplay &dp, EGLContext &cx, EGLConfig &cf)
{
    PFN_xrInitializeLoaderKHR il = nullptr; xrGetInstanceProcAddr(XR_NULL_HANDLE, "xrInitializeLoaderKHR", (PFN_xrVoidFunction *)&il);
    XrLoaderInitInfoAndroidKHR li{XR_TYPE_LOADER_INIT_INFO_ANDROID_KHR, nullptr, app->activity->vm, app->activity->clazz}; if (il) il((XrLoaderInitInfoBaseHeaderKHR *)&li);
    uint32_t n = 0; xrEnumerateInstanceExtensionProperties(nullptr, 0, &n, nullptr); std::vector<XrExtensionProperties> ex(n, {XR_TYPE_EXTENSION_PROPERTIES}); xrEnumerateInstanceExtensionProperties(nullptr, n, &n, ex.data());
    bool conv = false; for (auto &q : ex) conv |= !strcmp(q.extensionName, "XR_KHR_convert_timespec_time");
    bool rate = false; for (auto &q : ex) rate |= !strcmp(q.extensionName, "XR_FB_display_refresh_rate");
    const char *en[] = { XR_KHR_ANDROID_CREATE_INSTANCE_EXTENSION_NAME, XR_KHR_OPENGL_ES_ENABLE_EXTENSION_NAME, nullptr, nullptr }; uint32_t ne = 2; if (rate) en[ne++] = "XR_FB_display_refresh_rate"; if (conv) en[ne++] = "XR_KHR_convert_timespec_time";
    XrInstanceCreateInfoAndroidKHR ia{XR_TYPE_INSTANCE_CREATE_INFO_ANDROID_KHR, nullptr, app->activity->vm, app->activity->clazz}; XrInstanceCreateInfo ic{XR_TYPE_INSTANCE_CREATE_INFO, &ia};
    snprintf(ic.applicationInfo.applicationName, sizeof ic.applicationInfo.applicationName, "TwinFrameXR"); ic.applicationInfo.apiVersion = XR_MAKE_VERSION(1, 0, 0); ic.enabledExtensionCount = ne; ic.enabledExtensionNames = en;
    XrResult r = xrCreateInstance(&ic, &x.in); if (XR_FAILED(r)) { LOG("xrCreateInstance %d", (int)r); return false; }
    XrSystemGetInfo sg{XR_TYPE_SYSTEM_GET_INFO, nullptr, XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY}; if (XR_FAILED(r = xrGetSystem(x.in, &sg, &x.sys))) { LOG("xrGetSystem %d", (int)r); return false; }
    dp = eglGetDisplay(EGL_DEFAULT_DISPLAY); eglInitialize(dp, nullptr, nullptr); EGLint c = 0; const EGLint ca[] = { EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_NONE };
    eglChooseConfig(dp, ca, &cf, 1, &c); const EGLint xa[] = { EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE }, pa[] = { EGL_WIDTH, 16, EGL_HEIGHT, 16, EGL_NONE }; cx = eglCreateContext(dp, cf, EGL_NO_CONTEXT, xa);
    EGLSurface pb = eglCreatePbufferSurface(dp, cf, pa); if (!c || !eglMakeCurrent(dp, pb, pb, cx)) { LOG("EGL %x", eglGetError()); return false; }
    PFN_xrGetOpenGLESGraphicsRequirementsKHR gr = nullptr; xrGetInstanceProcAddr(x.in, "xrGetOpenGLESGraphicsRequirementsKHR", (PFN_xrVoidFunction *)&gr); XrGraphicsRequirementsOpenGLESKHR rq{XR_TYPE_GRAPHICS_REQUIREMENTS_OPENGL_ES_KHR}; if (gr) gr(x.in, x.sys, &rq);
    XrGraphicsBindingOpenGLESAndroidKHR gb{XR_TYPE_GRAPHICS_BINDING_OPENGL_ES_ANDROID_KHR, nullptr, dp, cf, cx}; XrSessionCreateInfo sc{XR_TYPE_SESSION_CREATE_INFO, &gb, 0, x.sys}; if (XR_FAILED(r = xrCreateSession(x.in, &sc, &x.s))) { LOG("xrCreateSession %d", (int)r); return false; }
    XrReferenceSpaceCreateInfo rs{XR_TYPE_REFERENCE_SPACE_CREATE_INFO, nullptr, XR_REFERENCE_SPACE_TYPE_LOCAL, {{0, 0, 0, 1}, {0, 0, 0}}}; XC(xrCreateReferenceSpace(x.s, &rs, &x.local)); rs.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_VIEW; XC(xrCreateReferenceSpace(x.s, &rs, &x.view));
    uint32_t nf = 0; xrEnumerateSwapchainFormats(x.s, 0, &nf, nullptr); std::vector<int64_t> fm(nf); xrEnumerateSwapchainFormats(x.s, nf, &nf, fm.data()); bool srgb = false; for (auto f : fm) srgb |= f == GL_SRGB8_ALPHA8; if (!srgb) { LOG("sin formato sRGB"); return false; }
    // Lienzo: con realce, el tamano que recomienda la Quest (menos perdida al volver a ampliar); sin realce, 1152x1296 como hasta la v1.28.
    uint32_t vn = 0; XrViewConfigurationView vc[2] = { {XR_TYPE_VIEW_CONFIGURATION_VIEW}, {XR_TYPE_VIEW_CONFIGURATION_VIEW} };
    if (XR_SUCCEEDED(xrEnumerateViewConfigurationViews(x.in, x.sys, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 2, &vn, vc)) && vn == 2) {
        x.W = (int)vc[0].recommendedImageRectWidth; x.H = (int)vc[0].recommendedImageRectHeight; LOG("tamano recomendado %dx%d", x.W, x.H);
        if (x.W < x.w) x.W = x.w; if (x.H < x.h) x.H = x.h; if (x.W > 2048) x.W = 2048; if (x.H > 2208) x.H = 2208;
    }
    for (int e = 0; e < 2; e++) {
        XrSwapchainCreateInfo si{XR_TYPE_SWAPCHAIN_CREATE_INFO, nullptr, 0, XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_SAMPLED_BIT, GL_SRGB8_ALPHA8, 1, (uint32_t)x.W, (uint32_t)x.H, 1, 1, 1}; if (XR_FAILED(r = xrCreateSwapchain(x.s, &si, &x.sc[e]))) { LOG("xrCreateSwapchain %d", (int)r); return false; }
        uint32_t k = 0; xrEnumerateSwapchainImages(x.sc[e], 0, &k, nullptr); x.im[e].assign(k, {XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_ES_KHR}); XC(xrEnumerateSwapchainImages(x.sc[e], k, &k, (XrSwapchainImageBaseHeader *)x.im[e].data()));
    }
    if (conv) {                                     // la medida del retraso supone que las dos horas son la misma: se comprueba y se apunta
        PFN_xrVoidFunction fn = nullptr; xrGetInstanceProcAddr(x.in, "xrConvertTimespecTimeToTimeKHR", &fn); timespec ts{}; clock_gettime(CLOCK_MONOTONIC, &ts); XrTime xt = 0;
        if (fn && XR_SUCCEEDED(((XrResult(XRAPI_PTR *)(XrInstance, const timespec *, XrTime *))fn)(x.in, &ts, &xt))) LOG("reloj: diferencia %lld ns", (long long)(xt - (XrTime)ts.tv_sec * 1000000000ll - ts.tv_nsec));
    }
    if (rate) {                                     // 90 Hz: cada imagen de 30 dura 3 refrescos exactos
        PFN_xrRequestDisplayRefreshRateFB rf = nullptr; xrGetInstanceProcAddr(x.in, "xrRequestDisplayRefreshRateFB", (PFN_xrVoidFunction *)&rf); if (rf) LOG("90 Hz -> %d", (int)rf(x.s, 90.f));
    }
    XrActionSetCreateInfo ac{XR_TYPE_ACTION_SET_CREATE_INFO}; strcpy(ac.actionSetName, "main"); strcpy(ac.localizedActionSetName, "main"); XC(xrCreateActionSet(x.in, &ac, &x.as));
    XrActionCreateInfo an{XR_TYPE_ACTION_CREATE_INFO}; an.actionType = XR_ACTION_TYPE_BOOLEAN_INPUT; strcpy(an.actionName, "exit"); strcpy(an.localizedActionName, "Salir de la VR del juego"); XC(xrCreateAction(x.as, &an, &x.exit));
    strcpy(an.actionName, "nivel"); strcpy(an.localizedActionName, "Cambiar la nitidez"); XC(xrCreateAction(x.as, &an, &x.lvl));
    strcpy(an.actionName, "centrar"); strcpy(an.localizedActionName, "Centrar la vista"); XC(xrCreateAction(x.as, &an, &x.mid));
    XrPath b5, b6; xrStringToPath(x.in, "/user/hand/right/input/thumbstick/click", &b5); xrStringToPath(x.in, "/user/hand/left/input/thumbstick/click", &b6);
    XrPath pr, b1, b2, b3, b4; xrStringToPath(x.in, "/user/hand/right/input/b/click", &b3); xrStringToPath(x.in, "/user/hand/left/input/y/click", &b4); xrStringToPath(x.in, "/interaction_profiles/oculus/touch_controller", &pr); xrStringToPath(x.in, "/user/hand/right/input/a/click", &b1); xrStringToPath(x.in, "/user/hand/left/input/x/click", &b2);
    XrActionSuggestedBinding sb[6] = { { x.exit, b1 }, { x.exit, b2 }, { x.lvl, b3 }, { x.lvl, b4 }, { x.mid, b5 }, { x.mid, b6 } }; XrInteractionProfileSuggestedBinding sp{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING, nullptr, pr, 6, sb}; XC(xrSuggestInteractionProfileBindings(x.in, &sp));
    XrSessionActionSetsAttachInfo at{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO, nullptr, 1, &x.as}; XC(xrAttachSessionActionSets(x.s, &at));
    return true;
}
static void xr_events(Xr &x)
{
    XrEventDataBuffer b{XR_TYPE_EVENT_DATA_BUFFER};
    while (xrPollEvent(x.in, &b) == XR_SUCCESS) {
        if (b.type == XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED) {
            auto st = ((XrEventDataSessionStateChanged *)&b)->state; LOG("estado %d", (int)st); x.focus = st == XR_SESSION_STATE_FOCUSED || st == XR_SESSION_STATE_VISIBLE;
            if (st == XR_SESSION_STATE_READY) { XrSessionBeginInfo bi{XR_TYPE_SESSION_BEGIN_INFO, nullptr, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO}; XC(xrBeginSession(x.s, &bi)); x.on = true; }
            else if (st == XR_SESSION_STATE_STOPPING) { x.on = false; XC(xrEndSession(x.s)); }
            else if (st == XR_SESSION_STATE_EXITING || st == XR_SESSION_STATE_LOSS_PENDING) x.over = true;
        } else if (b.type == XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING) { auto *c = (XrEventDataReferenceSpaceChangePending *)&b; if (c->referenceSpaceType == XR_REFERENCE_SPACE_TYPE_LOCAL) { x.moved = c->changeTime > 0 ? c->changeTime : 1; LOG("la Quest recentro su vista"); } }
        else if (b.type == XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING) x.over = true;
        b = {XR_TYPE_EVENT_DATA_BUFFER};
    }
}
void android_main(android_app *app)
{
    JNIEnv *env; app->activity->vm->AttachCurrentThread(&env, nullptr);
    g_new = new rx_img(); g_draw = new rx_img(); g_tmp = new rx_img();
    const char *dir = app->activity->externalDataPath; Xr x; EGLDisplay dp; EGLContext cx; EGLConfig cf{};
    app->onAppCmd = [](android_app *, int32_t) {};
    wifi_fast(app);
    if (!net_open(app->activity->internalDataPath)) LOG("ERROR de red");
    if (!xr_init(app, x, dp, cx, cf)) { LOG("ERROR al iniciar"); ANativeActivity_finish(app->activity); return; }
    gl_init();
    Panel pan; if (!pn_open(pan, x.s, app->activity->assetManager)) LOG("panel: no disponible"); bool shows = false; uint64_t sp_try = 0; Flat fl; fl_open(fl, x.s); if (!fl.ok) LOG("pantalla plana: no disponible"); static Center mid;      // la red ya esta en marcha: la presentacion no retrasa la conexion
    char p[512]; snprintf(p, sizeof p, "%s/medida_%ld.csv", dir ? dir : "/sdcard", (long)time(nullptr)); FILE *csv = fopen(p, "w"); LOG("medida: %s", csv ? p : "NO");
    if (csv) fprintf(csv, "ms,fotograma,cabeza,retraso_ms,nivel,lectura_us,envio_us,juego_us,paquetes,esperados,perdidos_total,recibidos_total,giro_corregido_grados,rellenos,repetidos_total,tarde_total,sin_ensenar_total,realce,refrescos_perdidos,sonido_ms,sonido_huecos,sonido_modo\n");
    uint32_t seq = 0, lat = 0, shown = 0, secs = 0, late = 0; uint64_t t0 = now_us(), hold = 0, rep = t0, exit_until = 0; bool have = false; double latsum = 0; uint32_t latn = 0; uint32_t last_fr = 0; double ema = 0;
    while (!app->destroyRequested && !x.over) {
        int ev; android_poll_source *src; while (ALooper_pollOnce(x.on ? 0 : 50, nullptr, &ev, (void **)&src) >= 0) { if (src) src->process(app, src); if (app->destroyRequested) break; }
        xr_events(x); if (!x.on) continue;
        XrFrameState fs{XR_TYPE_FRAME_STATE}; if (XR_FAILED(xrWaitFrame(x.s, nullptr, &fs))) continue; xrBeginFrame(x.s, nullptr);
        uint64_t t = now_us(); XrTime show = fs.predictedDisplayTime;     // mismo reloj que CLOCK_MONOTONIC, en nanosegundos
        // salir: A o X durante 2 s; toque corto: poner o quitar el realce
        XrActiveActionSet aa{x.as, XR_NULL_PATH}; XrActionsSyncInfo si{XR_TYPE_ACTIONS_SYNC_INFO, nullptr, 1, &aa}; xrSyncActions(x.s, &si); XrActionStateGetInfo gi{XR_TYPE_ACTION_STATE_GET_INFO, nullptr, x.exit}; XrActionStateBoolean ab{XR_TYPE_ACTION_STATE_BOOLEAN}; xrGetActionStateBoolean(x.s, &gi, &ab);
        if (ab.isActive && ab.currentState) { if (!hold) hold = t; if (t - hold > 2000000) exit_until = t + 1000000; }
        else { if (hold && t - hold < 600000) { if (!shows) { if (pan.page == 0) pan.until = 1; else pan.page = 1; } else { g_sharp = !g_sharp; LOG("realce %s", g_sharp ? "SI" : "NO"); } } hold = 0; }      // toque corto de A o X: realce
        // B o Y, toque corto: nitidez automatico -> 5 -> 4 -> 3 -> 2 -> 1 -> automatico. Un segundo apretado: sonido Quest y TV -> solo Quest -> solo TV
        static uint32_t want = 0; static uint64_t bhold = 0; static bool bdone = false; static int smode = 0; gi.action = x.lvl; ab = {XR_TYPE_ACTION_STATE_BOOLEAN}; xrGetActionStateBoolean(x.s, &gi, &ab);
        if (ab.isActive && ab.currentState) { if (!bhold) { bhold = t; bdone = false; } if (!bdone && t - bhold > 1000000) { bdone = true; smode = (smode + 1) % 3; LOG("sonido: %s", smode == 0 ? "Quest y TV" : smode == 1 ? "solo Quest" : "solo TV"); } }
        else { if (bhold && !bdone) { if (!shows) { if (pan.page == 0) pan.until = 1; else pan.page = pan.page < (int)pan.about.size() + 1 ? pan.page + 1 : 1; } else { want = want ? want - 1 : CAD_LEVELS; LOG("nivel pedido %u", want); } } bhold = 0; }
        if (g_sp_dead.exchange(false)) { sp_close(); if (x.focus) sp_open(); }
        if (x.focus && !g_au && t > sp_try) { sp_try = t + 5000000; sp_open(); } else if (!x.focus && g_au) sp_close();
        // cabeza: donde estara al mostrarse este refresco
        XrSpaceLocation loc{XR_TYPE_SPACE_LOCATION}; xrLocateSpace(x.view, x.local, show, &loc); bool ok = loc.locationFlags & XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
        float hq[4] = { loc.pose.orientation.x, loc.pose.orientation.y, loc.pose.orientation.z, loc.pose.orientation.w };
#ifdef DIAG
        static const int ord[5] = { 4, 0, 1, 2, 3 }; int mode = ord[(t - t0) / 8000000 % 5]; static const float mc[5][4] = { {1,0,0,1}, {0,1,0,1}, {0,0,1,1}, {1,1,0,1}, {1,0,1,1} };
#else
        const int mode = 3; static const float mc[5][4] = {};
#endif
        // 0: la Quest coloca la imagen antigua; 1: igual sin adelanto; 2: como 0 con rejilla propia; 3: la coloca la app; 4: rejilla propia con la vista normal (control)
        XrViewLocateInfo vl{XR_TYPE_VIEW_LOCATE_INFO, nullptr, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, show, x.local}; XrViewState vs{XR_TYPE_VIEW_STATE}; XrView vw[2] = { {XR_TYPE_VIEW}, {XR_TYPE_VIEW} }; uint32_t nv = 0; bool vok = XR_SUCCEEDED(xrLocateViews(x.s, &vl, &vs, 2, &nv, vw)) && nv == 2 && (vs.viewStateFlags & XR_VIEW_STATE_ORIENTATION_VALID_BIT);
        // A la PS4 se le pide la vista de cuando la imagen se vaya a ensenar, no la de ahora: lo que falle lo corrige la Quest.
        float pq[4] = { hq[0], hq[1], hq[2], hq[3] }; double lead = ema - (show / 1000 - (double)t) / 1000; if (lead > 130) lead = 130;
        static float hist[5][4]; static XrTime hshow; static int nh = 0;      // posturas de los ultimos 5 refrescos
        double gap = hshow ? (double)(show - hshow) * 1e-6 : 0; if (!ok || gap < 5 || gap > 20) nh = 0;
        if (ok) { memmove(hist[1], hist[0], sizeof hist[0] * 4); memcpy(hist[0], hq, sizeof hq); nh++; }
        static uint32_t miss = 0; if (hshow && fs.predictedDisplayPeriod > 0) { int64_t k = (show - hshow + fs.predictedDisplayPeriod / 2) / fs.predictedDisplayPeriod - 1; if (k > 0 && k < 90) miss += (uint32_t)k; }   // refrescos que no llegamos a dibujar
        hshow = show;
        // Centrar: un joystick apretado, o el boton Meta mantenido (entonces la Quest mueve su propio frente y el nuestro vuelve a cero).
        static bool mwas = false; gi.action = x.mid; ab = {XR_TYPE_ACTION_STATE_BOOLEAN}; xrGetActionStateBoolean(x.s, &gi, &ab); bool mp = ab.isActive && ab.currentState;
        if (mp && !mwas && ok) { mid.here(hq); fl.placed = pan.placed = false; LOG("vista centrada"); } mwas = mp;
        if (x.moved && show >= x.moved) { x.moved = 0; mid.zero(); fl.placed = pan.placed = false; nh = 0; }
        if (ok && lead > 1 && nh >= 5) q_ahead(hist, (float)gap, (float)lead, pq); { float k = 1 / sqrtf(pq[0] * pq[0] + pq[1] * pq[1] + pq[2] * pq[2] + pq[3] * pq[3]); for (float &v : pq) v *= k; }
        if (ok && x.focus && g_sock >= 0) {
            cad_head_pkt h; float gq[4]; mid.send(++seq, pq, gq); pthread_mutex_lock(&g_mx); rx_head(&g_rx, &h, seq, t, gq, (t < exit_until ? CAD_F_EXIT : 0) | (smode < 2 && g_au ? CAD_F_AUDIO : 0) | (smode == 1 && g_au ? CAD_F_MUTE : 0) | want << 4, lat); pthread_mutex_unlock(&g_mx);
            sendto(g_sock, &h, sizeof h, 0, (sockaddr *)&g_ps4, sizeof g_ps4);
        }
        bool fresh = false; uint64_t when = 0; uint32_t lost = 0, got = 0, dup = 0, lat2 = 0, held = 0;
        pthread_mutex_lock(&g_mx); if (g_fresh) { rx_img *q = g_draw; g_draw = g_new; g_new = q; g_fresh = false; fresh = true; when = rx_when(&g_rx, g_draw->headseq); } lost = g_rx.lost; got = g_rx.got; dup = g_rx.dup; lat2 = g_rx.late; held = g_rx.held; pthread_mutex_unlock(&g_mx);
        if (fresh) {
            g_sp.image((uint64_t)g_draw->t0[1] << 32 | g_draw->t0[0], show / 1000); have = true; shown++; const bool flat = g_draw->level == CAD_FLAT;
            if (!flat) { float w[4]; mid.got(g_draw->headseq, when != 0, g_draw->q, w); memcpy(g_draw->q, w, sizeof w); }      // del frente del juego al de la sala
            for (int e = 0; e < (flat ? 1 : 2); e++) for (uint32_t z = 0; z < g_draw->g.nz; z++) { glBindTexture(GL_TEXTURE_2D, g_tex[e][z]); glPixelStorei(GL_UNPACK_ROW_LENGTH, RX_W); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, g_draw->g.z[z].nx, g_draw->g.z[z].ny, GL_RGBA, GL_UNSIGNED_BYTE, g_draw->px[e][z]); }
            glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
            if (flat && fl.ok) fl_draw(fl, g_draw);
            double ms = when ? (show / 1000 - (double)when) / 1000 : 0; if (when) { ema = ema > 0 ? ema * .9 + (ms < 300 ? ms : 300) * .1 : ms; lat = (uint32_t)(ms * 1000); latsum += ms; latn++; }
            float d = 0; for (int i = 0; i < 4; i++) d += hq[i] * g_draw->q[i]; d = fabsf(d) > 1 ? 1 : fabsf(d);
            if (csv) fprintf(csv, "%.1f,%u,%u,%.1f,%u,%u,%u,%u,%u,%u,%u,%u,%.2f,%u,%u,%u,%u,%d,%u,%.1f,%u,%d\n", (t - t0) / 1000., g_draw->frame, g_draw->headseq, ms, g_draw->level, g_draw->read_us, g_draw->age_us, g_draw->game_us, g_draw->got, g_draw->want, lost, got, flat ? 0.f : 2 * acosf(d) * 57.29578f, g_draw->fixed, dup, lat2, held, g_sharp, miss, g_sp.floor_ ? (g_sp.want - g_sp.floor_) / 1000. : 0, g_sp.n_gap, smode);
            if (last_fr && g_draw->frame - last_fr > 2) late++; last_fr = g_draw->frame;
        }
        bool live = have && t - g_draw->at < 5000000;      // en un corte se conserva la ultima imagen, girandola: en plena mision no aparece ningun panel
        if (!pan.until && ok && x.focus) pan.until = t + (uint64_t)(atof(pan.k["segundos"].c_str()) * 1e6);
        if (live) { pan.page = 1; pan.placed = false; } else if (pan.page == 0 && pan.until && t > pan.until) pan.page = 1;     // si ya hay imagen, la presentacion se corta
        const bool plain = live && g_draw->level == CAD_FLAT, vr = live && !plain; if (!plain) fl.placed = false;
        shows = live; XrCompositionLayerQuad quad; bool panel = plain ? fl.ok && fl.full && ok : !live && ok && pn_layer(pan, env, g_sock < 0 ? 2 : t - g_last_rx < 1500000 ? 1 : 0, hq, loc.pose.position, x.local, quad); const rx_img *f = g_draw; if (plain && panel) fl_layer(fl, f, hq, loc.pose.position, x.local, quad);
        XrCompositionLayerProjectionView pv[2]; XrCompositionLayerProjection pl{XR_TYPE_COMPOSITION_LAYER_PROJECTION}; const XrCompositionLayerBaseHeader *ly = (XrCompositionLayerBaseHeader *)&pl;
        const float *q = vr ? f->q : hq; float n = 1.f / sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
        const int vw_ = g_sharp ? x.W : x.w, vh_ = g_sharp ? x.H : x.h;
        for (int e = 0; e < 2; e++) {
            uint32_t i = 0; XC(xrAcquireSwapchainImage(x.sc[e], nullptr, &i)); XrSwapchainImageWaitInfo wi{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO, nullptr, 100000000}; XC(xrWaitSwapchainImage(x.sc[e], &wi));
            glBindFramebuffer(GL_FRAMEBUFFER, g_fbo); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, x.im[e][i].image, 0); glViewport(0, 0, vw_, vh_); glDisable(GL_CULL_FACE); glDisable(GL_BLEND); glDisable(GL_DEPTH_TEST); glDisable(GL_SCISSOR_TEST); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); glUseProgram(g_prog);
            bool mine = vr && vok && mode >= 3; float uv[4] = { .41862f, .39592f, e ? .49454f : .50546f, .5f }; if (vr) memcpy(uv, f->uv + e * 4, sizeof uv);
            const float ft[4] = { (0 - uv[2]) / uv[0], (1 - uv[2]) / uv[0], -(1 - uv[3]) / uv[1], uv[3] / uv[1] }, one[4] = { 0, 0, 0, 1 }, *vq = &vw[e].pose.orientation.x, vt[4] = { tanf(vw[e].fov.angleLeft), tanf(vw[e].fov.angleRight), tanf(vw[e].fov.angleDown), tanf(vw[e].fov.angleUp) };
            if (mine) draw_warp(f, e, vt, mode == 4 ? one : q, vq, uv, mode == 4, mc[mode]);
            else if (vr && mode == 2) draw_warp(f, e, ft, one, q, uv, true, mc[mode]);
            else if (vr) for (uint32_t z = 0; z < f->g.nz; z++) draw_zone(f, e, (int)z);
            else if (!panel) { glUniform4f(u_r, .3f, .3f, .7f, .7f); bool up = t - g_last_rx < 1500000; if (g_sock < 0) glUniform4f(u_m, 1.f, .2f, .2f, 1); else glUniform4f(u_m, up ? .2f : .6f, up ? .7f : .6f, up ? 1.f : .6f, 1); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); }   // rojo: sin direccion; gris: esperando a la PS4; azul: hay senal sin imagen
#ifdef DIAG
            if (vr && mode < 2) { glEnable(GL_SCISSOR_TEST); glScissor((int)(x.w * .48f), (int)(x.h * .60f), (int)(x.w * .04f), (int)(x.h * .04f)); glClearColor(mc[mode][0], mc[mode][1], mc[mode][2], 1); glClear(GL_COLOR_BUFFER_BIT); glDisable(GL_SCISSOR_TEST); }
#endif
            XC(xrReleaseSwapchainImage(x.sc[e], nullptr));
            pv[e] = {XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}; pv[e].pose.orientation = { q[0] * n, q[1] * n, q[2] * n, q[3] * n };
            XrVector3f o = turn(q, e ? .0315f : -.0315f); pv[e].pose.position = { loc.pose.position.x + o.x, loc.pose.position.y + o.y, loc.pose.position.z + o.z };
            pv[e].fov = { atanf((0 - uv[2]) / uv[0]), atanf((1 - uv[2]) / uv[0]), atanf(uv[3] / uv[1]), atanf(-(1 - uv[3]) / uv[1]) };
            if (mine) { pv[e].pose = vw[e].pose; pv[e].fov = vw[e].fov; }
            pv[e].subImage = { x.sc[e], { {0, 0}, {vw_, vh_} }, 0 };
        }
#ifdef DIAG
        static FILE *dg = nullptr; if (!dg) { snprintf(p, sizeof p, "%s/diag.csv", dir ? dir : ""); dg = fopen(p, "w"); } if (dg) fprintf(dg, "%.2f,%d,%u,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n", (t - t0) / 1000., mode, f->frame, hq[0], hq[1], hq[2], hq[3], q[0], q[1], q[2], q[3]);
#endif
        pl.space = x.local; pl.viewCount = 2; pl.views = pv; const XrCompositionLayerBaseHeader *lys[2] = { ly, (const XrCompositionLayerBaseHeader *)&quad }; XrFrameEndInfo fe{XR_TYPE_FRAME_END_INFO, nullptr, show, XR_ENVIRONMENT_BLEND_MODE_OPAQUE, ok && fs.shouldRender ? panel ? 2u : 1u : 0u, lys}; XC(xrEndFrame(x.s, &fe));
        if (t - rep > 2000000) { LOG("img/s %.1f retraso %.0f ms nivel %u perdidos %u de %u saltos %u refrescos perdidos %u realce %d juego %u us lectura %u us sonido: %u paquetes, espera %.0f ms, huecos %u, saltos %u, velocidad %.4f", shown * 1e6 / (t - rep), latn ? latsum / latn : 0, live ? f->level : 0, lost, lost + got, late, miss, g_sharp, f->game_us, f->read_us, g_sp.n_pk, g_sp.floor_ ? (g_sp.want - g_sp.floor_) / 1000. : 0, g_sp.n_gap, g_sp.n_jump, g_sp.rate); shown = 0; latsum = 0; latn = 0; rep = t; if (csv && ++secs % 2 == 0) fflush(csv); }
    }
    sp_close(); g_run = false; if (csv) fclose(csv); LOG("fin"); ANativeActivity_finish(app->activity);
    while (!app->destroyRequested) { int ev; android_poll_source *src; if (ALooper_pollOnce(100, nullptr, &ev, (void **)&src) >= 0 && src) src->process(app, src); }
    exit(0);
}
