// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// App de la Quest para la cadena minima (hito 1). Muestra cada ojo con el campo de vision que uso el juego y con la postura con que lo dibujo:
// el sistema de la Quest corrige el giro que haya habido desde entonces. Envia el giro de la cabeza a la PS4 en cada refresco.
// Busca la PS4 en la red local (busca.h) y solo habla con ella. Guarda medida.csv en su propia carpeta. Los mandos hacen de mando de PS4 (mandos.h); boton menu mantenido: nuestro menu.
#include <android/log.h>
#include <android_native_app_glue.h>
#include <EGL/egl.h>
#include <GLES3/gl32.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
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
#include "mandos.h"
#include "busca.h"
#include "lanza.h"
#include <algorithm>
#include <aaudio/AAudio.h>
#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "PS4QuestVR", __VA_ARGS__)
#define XC(x) do { XrResult r_ = (x); if (XR_FAILED(r_)) LOG("ERROR %d en %s", (int)r_, #x); } while (0)
static uint64_t g_iqus, g_iqn; static uint32_t g_iqmax;      // lo que cuesta abrir cada paquete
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
static Vib g_vib; static rx_state g_rx; static rx_img *g_new, *g_draw, *g_tmp; static bool g_fresh; static pthread_mutex_t g_mx = PTHREAD_MUTEX_INITIALIZER;
static int g_sock = -1; static std::atomic<bool> g_run{true}; static std::atomic<uint64_t> g_last_rx{0};
static Launch g_lz;      // con g_mx
#include "portadas.h"
static Search g_se; static char g_ipf[512];                                     // solo del hilo de red
static bool g_asking = false;      // preguntando si cerrar el juego: B es "no"
static Closer g_cl; static std::atomic<bool> g_wake{false}; static std::atomic<uint32_t> g_rsv{0}; static std::atomic<int> g_picked{-1};      // g_cl: con g_mx. g_wake: el plugin sabe despertar el lanzador
static std::atomic<uint32_t> g_peer{0}, g_code{0}, g_wait{0}, g_played{0}, g_spread{0}; static std::atomic<bool> g_net{false}, g_met{false}, g_hand{false}, g_hand2{false};      // direccion de la PS4 y lo que cuenta de si misma
static struct { cad_both_pkt b; uint32_t n; uint64_t at; } g_copy;              // con g_mx: lo ultimo enviado, para repetirlo 4 ms despues por si se perdio
static void net_to(uint32_t ip, const void *p, size_t n, uint16_t port = CAD_PORT) { if (!ip) return; sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(port); a.sin_addr.s_addr = ip; sendto(g_sock, p, n, 0, (sockaddr *)&a, sizeof a); }
static void net_mine()                                                          // la red en la que esta la Quest: direccion y mascara
{
    ifaddrs *l = nullptr; uint32_t me = 0, mask = 0; if (getifaddrs(&l)) return;
    for (ifaddrs *i = l; i; i = i->ifa_next) {
        if (!i->ifa_addr || !i->ifa_netmask || i->ifa_addr->sa_family != AF_INET || !(i->ifa_flags & IFF_UP) || (i->ifa_flags & (IFF_LOOPBACK | IFF_POINTOPOINT))) continue;
        uint32_t a = ((sockaddr_in *)i->ifa_addr)->sin_addr.s_addr; if (bs_private(a) && (!me || !strncmp(i->ifa_name, "wlan", 4))) { me = a; mask = ((sockaddr_in *)i->ifa_netmask)->sin_addr.s_addr; }
    }
    freeifaddrs(l); g_se.me = me; g_se.mask = mask; g_net = me != 0;
}
static void net_find(uint64_t t)                                                // si hace 3 s que no llega nada: buscar
{
    static uint64_t mine = 0; static uint32_t seq = 0; uint32_t o[3]; const uint64_t l = g_last_rx; const bool quiet = !l || t - l > 3000000;
    if (quiet && t - mine > 5000000) { mine = t; net_mine(); }
    int k = g_se.tick(t, quiet, o); cad_find_pkt f{ CAD_MAGIC_D, ++seq, CAD_KEY, CAD_VER, 0 }; for (int i = 0; i < k; i++) net_to(o[i], &f, sizeof f);
    // El lanzador de la PS4 (v1.42): mientras no hay juego se le pregunta dos veces por segundo. Con el juego en marcha, nada.
    lz_ask_pkt q; pthread_mutex_lock(&g_mx); if (g_lz.game >= 0 && (g_lz.st == GS_OPENING || g_lz.st == GS_OPENED)) g_picked = g_lz.game; if (!quiet && g_lz.st != GS_SEARCH) g_lz.done(); const uint32_t lip = g_lz.up(t) ? g_lz.ip : 0; const bool ask = quiet && g_lz.step(t, &q), go = ask && q.cmd == LZ_LAUNCH; pthread_mutex_unlock(&g_mx);
    { lz_ask_pkt c; pthread_mutex_lock(&g_mx); const int w = g_cl.step(t, &c); pthread_mutex_unlock(&g_mx); const uint32_t to = g_peer ? (uint32_t)g_peer : lip; if (w) net_to(to, &c, sizeof c, w == 2 ? CAD_PORT : LZ_PORT); }
    if (ask && lip) net_to(lip, &q, sizeof q, LZ_PORT);
    if (!lip && k > 0) { if (!ask) { q = {}; q.magic = LZ_MAGIC_Q; q.key = LZ_KEY; } if (!go) for (int i = 0; i < k; i++) net_to(o[i], &q, sizeof q, LZ_PORT); }
    if (lip && quiet && g_se.saved != lip) { g_se.saved = g_se.peer = lip; g_se.fresh = true; }      // la PS4 del lanzador es la del juego: asi se encuentra a la primera
    g_cv.ip = lip ? lip : g_se.saved;
    if (g_se.fresh) { g_se.fresh = false; char s[32]; in_addr a{ g_se.saved }; inet_ntop(AF_INET, &a, s, sizeof s); if (FILE *h = fopen(g_ipf, "w")) { fprintf(h, "%s\n", s); fclose(h); } LOG("PS4 encontrada en otra direccion: guardada"); }
}
static void *net_loop(void *)
{
    static uint8_t b[2048];
    while (g_run) {
        sockaddr_in a{}; socklen_t l = sizeof a; ssize_t n = recvfrom(g_sock, b, sizeof b, 0, (sockaddr *)&a, &l); uint64_t t = now_us();   // espera 2 ms como mucho
        net_find(t);
        { cad_both_pkt c; uint32_t cn = 0; pthread_mutex_lock(&g_mx); if (g_copy.n && t >= g_copy.at) { c = g_copy.b; cn = g_copy.n; g_copy.n = 0; } pthread_mutex_unlock(&g_mx); if (cn) net_to(g_peer, &c, cn); }
        if (n > 0) { const uint64_t l0 = g_last_rx; if (g_se.put(b, (int32_t)n, a.sin_addr.s_addr, t, !l0 || t - l0 > 3000000)) {
            if (a.sin_addr.s_addr == g_se.peer) { g_peer = g_se.peer; g_last_rx = t; g_met = true; g_code = g_se.st.state; g_wait = g_se.st.wait_s; g_played = g_se.st.vr_s; g_spread = g_se.st.spread; g_rsv = g_se.st.rsv; g_wake = (g_se.st.rsv & CAD_S_WAKE) != 0; g_hand2 = (g_se.st.rsv & CAD_S_HAND2) != 0; g_hand = (g_se.st.rsv & CAD_S_HAND) != 0; }
            continue; } }
        if (n > 0 && Launch::mine(b, (int32_t)n, a.sin_addr.s_addr)) { pthread_mutex_lock(&g_mx); g_lz.put(b, a.sin_addr.s_addr, t); if (a.sin_addr.s_addr == g_peer || !g_peer) g_cl.put(b, t); pthread_mutex_unlock(&g_mx); continue; }
        if (n >= 0 && a.sin_addr.s_addr != g_peer) continue;
        if (n > 0 && g_sp.put(b, (int32_t)n, (int64_t)t)) { g_last_rx = t; continue; }
        pthread_mutex_lock(&g_mx); if (n > 0 && g_vib.put(b, (int32_t)n, t)) { g_last_rx = t; n = 0; }
        const uint64_t iq_t = now_us();
        int k = n > 0 ? rx_packet(&g_rx, b, (int32_t)n, t, g_tmp) : 0;
        if (n > 4 && (*(const uint32_t *)b == CAD_MAGIC_I || *(const uint32_t *)b == CAD_MAGIC_X)) { const uint32_t u = (uint32_t)(now_us() - iq_t); g_iqus += u; g_iqn++; if (u > g_iqmax) g_iqmax = u; }
        if (n > 0) g_last_rx = t;
        if (!k) k = rx_tick(&g_rx, t, g_tmp);
        cad_nack_pkt nk; bool ask = rx_ask(&g_rx, t, &nk);                 // paquetes perdidos que aun llegarian a tiempo
        if (k) { rx_img *x = g_new; g_new = g_tmp; g_tmp = x; g_fresh = true; }
        pthread_mutex_unlock(&g_mx); if (ask) net_to(g_peer, &nk, sizeof nk);
    }
    return nullptr;
}
static bool net_open(const char *dir)
{
    // ip.txt: la ultima direccion que funciono. Si no esta o ya no vale, se busca.
    char ip[64] = ""; in_addr a{}; snprintf(g_ipf, sizeof g_ipf, "%s/ip.txt", dir ? dir : ""); if (FILE *f = fopen(g_ipf, "r")) { if (fscanf(f, "%63s", ip) != 1) ip[0] = 0; fclose(f); }
    if (inet_pton(AF_INET, ip, &a) != 1) a.s_addr = 0; LOG("direccion guardada: %s", a.s_addr ? "si" : "no");
    g_sock = socket(AF_INET, SOCK_DGRAM, 0); if (g_sock < 0) return false;
    int big = 4 << 20; setsockopt(g_sock, SOL_SOCKET, SO_RCVBUF, &big, sizeof big); timeval tv{0, 2000}; setsockopt(g_sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    int tos = 0xB8; setsockopt(g_sock, IPPROTO_IP, IP_TOS, &tos, sizeof tos);      // prioridad de video en el WiFi, si se respeta
    int yes = 1; setsockopt(g_sock, SOL_SOCKET, SO_BROADCAST, &yes, sizeof yes); net_mine(); g_se.start(a.s_addr, g_se.me, g_se.mask); g_peer = g_se.peer;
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
static const char *FW = "#version 320 es\nprecision highp float;uniform sampler2D s,s2;uniform vec4 f;uniform mat3 R,R0;uniform vec4 uvk,uv1;uniform vec4 k,k2,z2;uniform vec4 g;uniform vec4 mk;uniform vec2 wh;uniform float sh;in vec2 v;out vec4 o;"
    "vec3 lin(vec3 c){return mix(c/12.92,pow((c+.055)/1.055,vec3(2.4)),step(.04045,c));}"
    // Realce (A o X lo quita y lo pone). big: ampliacion suave de la vista completa (mitad Catmull-Rom, mitad B-spline, 9 lecturas; elegida por medida: misma fidelidad que la bilineal, sin sus rombos). fin: enfoque del centro segun
    // los 4 vecinos y sin salirse de sus valores, para no crear halos ni puntos que no existen. No inventa detalle: ni redes ni memoria de imagenes anteriores.
    BIG
    "vec3 fin(vec2 u){vec2 e=1./vec2(textureSize(s2,0));vec3 c=texture(s2,min(u,k2.zw)).rgb,l=texture(s2,min(u-vec2(e.x,0),k2.zw)).rgb,r=texture(s2,min(u+vec2(e.x,0),k2.zw)).rgb,"
    "a=texture(s2,min(u-vec2(0,e.y),k2.zw)).rgb,b=texture(s2,min(u+vec2(0,e.y),k2.zw)).rgb,m=min(c,min(min(l,r),min(a,b))),M=max(c,max(max(l,r),max(a,b)));"
    "return clamp(c+(4.*c-l-r-a-b)*.12,m,M);}"
    // Fuera del circulo que dibuja el juego no hay imagen: se prolonga el borde, suavizado y cada vez mas oscuro, en vez de negro de golpe.
    "vec3 rim(vec2 r,float R){vec3 c=vec3(0);float a=atan(r.y,r.x);for(int i=-3;i<=3;i++){float b=a+float(i)*.035;c+=texture(s,min((uvk.zw+vec2(cos(b),sin(b))*R/wh)*k.xy,k.zw)).rgb;}return c/7.*mix(1.,.25,smoothstep(0.,.35,(length(r)-R)/wh.y));}"
    // v1.37: la vista completa (R0, uvk) y el centro (R, uv1) llevan cada uno su propia postura: si a la nueva le falta borde, se deja el anterior, girado a su sitio, y nunca se mezclan trozos de dos posturas en la misma textura.
    "void main(){vec3 a0=vec3(mix(f.x,f.y,v.x),mix(f.z,f.w,v.y),-1.),d=R*a0,d0=R0*a0;vec3 c=vec3(0);"
    "if(g.x>.5){float a=degrees(atan(d.x,-d.z)),b=degrees(atan(d.y,length(d.xz)));vec2 q=abs(fract(vec2(a,b)/10.+.5)-.5)*10.;vec2 id=floor(vec2(a,b)/10.);c=vec3(fract(id.x*.37+id.y*.21),fract(id.x*.61+.3),fract(id.y*.43+.5))*.5;if(min(q.x*cos(radians(b)),q.y)<.4)c=vec3(1);}"
    "else{float a=0.;vec2 w=vec2(-1);if(z2.z>0.&&d.z<-.05){w=(vec2(d.x,-d.y)/-d.z*uv1.xy+uv1.zw-z2.xy)/z2.zw;vec2 j=min(w,1.-w)*z2.zw*wh;float b=min(j.x,j.y);a=sh>.5?smoothstep(2.,26.,b):step(0.,b);}"
    "if(a<1.&&d0.z<-.05){vec2 p=vec2(d0.x,-d0.y)/-d0.z*uvk.xy+uvk.zw;vec2 e=(p-uvk.zw)*wh;float Q=min(wh.y*.5,wh.x*min(uvk.z,1.-uvk.z))-14.;if(length(e)>wh.y*.5-14.||p.x<0.||p.x>1.)c=rim(e,Q);else if(p.y>=0.&&p.y<=1.)c=sh>.5?big(p*k.xy):texture(s,min(p*k.xy,k.zw)).rgb;}"
    "if(a>0.)c=mix(c,sh>.5?fin(w*k2.xy):texture(s2,min(w*k2.xy,k2.zw)).rgb,a);}"
    "vec2 e=abs(v-vec2(.5,.62));if(mk.a>.5&&max(e.x,e.y)<.02)c=mk.rgb;o=vec4(lin(c),1);}";
// Pantalla plana de las cargas: se amplia suave a un lienzo propio, que la Quest coloca como una pantalla quieta delante.
static const char *FP = "#version 320 es\nprecision highp float;uniform sampler2D s;uniform vec4 k;uniform float sh;in vec2 v;out vec4 o;vec3 lin(vec3 c){return mix(c/12.92,pow((c+.055)/1.055,vec3(2.4)),step(.04045,c));}"
    BIG "void main(){o=vec4(lin(sh>.5?big(v*k.xy):texture(s,min(v*k.xy,k.zw)).rgb),1);}";
static GLuint g_flat; static GLint f_r, f_k, f_sh;
static GLuint g_warp; static GLint w_f, w_R, w_R0, w_uv1, w_uv, w_k, w_k2, w_z2, w_g, w_mk, w_wh, w_sh; static bool g_sharp = true;
// v1.50: siempre Performance (65 grados comprimido). Un plugin que no lo conoce no lo mira y envia como siempre. Seguro: con un 0 en perfil.txt, en la carpeta de datos de la app, vuelve el envio original. Nada mas se acepta.
static uint32_t g_prof = 1;
static void iq_read(const char *dir, uint64_t t)
{
    static uint64_t at = 0; if (at && t - at < 2000000) return;
    at = t; FILE *f = fopen((std::string(dir) + "/perfil.txt").c_str(), "r"); const uint32_t p = f && fgetc(f) == '0' ? 0 : 1; if (f) fclose(f);
    if (p != g_prof) { g_prof = p; LOG("perfil %u: %s", p, iq_profs[p].name); }
}
#define IQ_ASK (g_prof ? CAD_F_IQ | g_prof << 13 : 0u)
static GLuint g_etc[2][2]; static const int ET_W[2] = { 288, 704 }, ET_H[2] = { 324, 704 };      // niveles de la GPU: la Quest lee ETC2 tal cual llega
static GLuint g_prog, g_fbo, g_tex[2][2]; static GLint u_r, u_k, u_m;
static void gl_init()
{
    auto sh = [](GLenum k, const char *s) { GLuint x = glCreateShader(k); glShaderSource(x, 1, &s, nullptr); glCompileShader(x); GLint ok; glGetShaderiv(x, GL_COMPILE_STATUS, &ok); if (!ok) { char l[512]; glGetShaderInfoLog(x, 512, nullptr, l); LOG("SHADER %s", l); } return x; };
    g_prog = glCreateProgram(); glAttachShader(g_prog, sh(GL_VERTEX_SHADER, VS)); glAttachShader(g_prog, sh(GL_FRAGMENT_SHADER, FS)); glLinkProgram(g_prog);
    u_r = glGetUniformLocation(g_prog, "r"); u_k = glGetUniformLocation(g_prog, "k"); u_m = glGetUniformLocation(g_prog, "m");
    g_warp = glCreateProgram(); glAttachShader(g_warp, sh(GL_VERTEX_SHADER, VS)); glAttachShader(g_warp, sh(GL_FRAGMENT_SHADER, FW)); glLinkProgram(g_warp); glUseProgram(g_warp);
    glUniform1i(glGetUniformLocation(g_warp, "s"), 0); glUniform1i(glGetUniformLocation(g_warp, "s2"), 1); glUniform4f(glGetUniformLocation(g_warp, "r"), 0, 0, 1, 1);
    w_f = glGetUniformLocation(g_warp, "f"); w_R = glGetUniformLocation(g_warp, "R"); w_uv = glGetUniformLocation(g_warp, "uvk"); w_R0 = glGetUniformLocation(g_warp, "R0"); w_uv1 = glGetUniformLocation(g_warp, "uv1"); w_k = glGetUniformLocation(g_warp, "k"); w_k2 = glGetUniformLocation(g_warp, "k2"); w_z2 = glGetUniformLocation(g_warp, "z2"); w_g = glGetUniformLocation(g_warp, "g"); w_wh = glGetUniformLocation(g_warp, "wh"); w_mk = glGetUniformLocation(g_warp, "mk"); w_sh = glGetUniformLocation(g_warp, "sh");
    g_flat = glCreateProgram(); glAttachShader(g_flat, sh(GL_VERTEX_SHADER, VS)); glAttachShader(g_flat, sh(GL_FRAGMENT_SHADER, FP)); glLinkProgram(g_flat); f_r = glGetUniformLocation(g_flat, "r"); f_k = glGetUniformLocation(g_flat, "k"); f_sh = glGetUniformLocation(g_flat, "sh");
    glGenFramebuffers(1, &g_fbo); glGenTextures(4, &g_tex[0][0]); GLuint va; glGenVertexArrays(1, &va); glBindVertexArray(va);
    for (int i = 0; i < 4; i++) { glBindTexture(GL_TEXTURE_2D, g_tex[i / 2][i % 2]); glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, RX_W, RX_H); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); }
    glGenTextures(4, &g_etc[0][0]);
    for (int i = 0; i < 4; i++) { glBindTexture(GL_TEXTURE_2D, g_etc[i / 2][i % 2]); glTexStorage2D(GL_TEXTURE_2D, 1, GL_COMPRESSED_RGB8_ETC2, ET_W[i % 2], ET_H[i % 2]); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); }
}
static bool f_etc(const rx_img *f) { return f->level >= CAD_GPU; }
static GLuint f_tex(const rx_img *f, int e, int z) { return f_etc(f) ? g_etc[e][z] : g_tex[e][z]; }
static void k_set(const rx_img *f, int z, GLint at) { const cad_zone *q = &f->g.z[z]; float W = f_etc(f) ? (float)ET_W[z] : (float)RX_W, H = f_etc(f) ? (float)ET_H[z] : (float)RX_H; glUniform4f(at, q->nx / W, q->ny / H, (q->nx - .5f) / W, (q->ny - .5f) / H); }
// La imagen de la PS4 empieza por arriba y OpenGL por abajo: el rectangulo va invertido en vertical.
static void draw_zone(const rx_img *f, int e, int z)
{
    const float *c = f->g.rc[e][z], x0 = c[0], x1 = c[0] + c[2], y0 = c[1], y1 = c[1] + c[3];
    glBindTexture(GL_TEXTURE_2D, f_tex(f, e, z)); glUniform4f(u_r, x0, 1.f - y0, x1, 1.f - y1); k_set(f, z, u_k); glUniform4f(u_m, 1, 0, 0, 0); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}
// Borde de cada ojo en los niveles de la GPU: la ultima vista completa buena, con su propia postura (ya en la sala) y su propio campo de vision.
struct Edge { bool ok; float q[4], uv[4]; uint64_t at; }; static Edge g_edge[2]; static uint32_t g_kept;
static bool edge_keep(const Edge &b, bool holes, uint64_t t) { return holes && b.ok && t - b.at < 200000; }      // conservar el anterior: solo si a la nueva le falta algo que se ve y la de antes es de hace menos de 0,2 s
// Giro de la vista (columnas) pasado al sistema de la imagen.
static void m_set(GLint at, const float *qi, const float *qv)
{
    float a[4] = { -qi[0], -qi[1], -qi[2], qi[3] }, b[4] = { qv[0], qv[1], qv[2], qv[3] }, q[4] = {
        a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0],
        a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2] };
    float x = q[0], y = q[1], z = q[2], w = q[3], M[9] = { 1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w), 2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w), 2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y) };
    glUniformMatrix3fv(at, 1, GL_FALSE, M);
}
// tan4: tangentes izquierda, derecha, abajo, arriba.
static void draw_warp(const rx_img *f, int e, const float *tan4, const float *qi, const float *qv, const float *uv, bool grid, const float *mk)
{
    const bool own = !grid && f_etc(f) && g_edge[e].ok; const float *u0 = own ? g_edge[e].uv : uv;
    glUseProgram(g_warp); glUniform4fv(w_f, 1, tan4); m_set(w_R, qi, qv); m_set(w_R0, own ? g_edge[e].q : qi, qv); glUniform4fv(w_uv, 1, u0); glUniform4fv(w_uv1, 1, uv); glUniform2f(w_wh, f->w ? (float)f->w : 1152.f, f->h ? (float)f->h : 1296.f); glUniform4f(w_g, grid, 0, 0, 0); glUniform4fv(w_mk, 1, mk); glUniform1f(w_sh, g_sharp ? 1.f : 0.f);
    if (!grid) {
        const float *c2 = f->g.rc[e][1]; k_set(f, 0, w_k);
        if (f->g.nz > 1) { k_set(f, 1, w_k2); glUniform4fv(w_z2, 1, c2); } else glUniform4f(w_z2, 0, 0, 0, 0);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, f_tex(f, e, 1)); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, f_tex(f, e, 0));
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
#include "area.h"
#include "galeria.h"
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
    glUseProgram(g_flat); glUniform4f(f_k, (float)q->nx / RX_W, (float)q->ny / RX_H, (q->nx - .5f) / RX_W, (q->ny - .5f) / RX_H); glUniform1f(f_sh, g_sharp ? 1.f : 0.f); glActiveTexture(GL_TEXTURE0);
    if (!cad_is_tv(&f->g)) { glUniform4f(f_r, 0, 1, 1, 0); glBindTexture(GL_TEXTURE_2D, g_tex[0][0]); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); }
    else for (int e = 0; e < 2; e++) for (int z = 0; z < 2; z++) { glUniform4f(f_r, e * .5f, 1 - z * .5f, e * .5f + .5f, .5f - z * .5f); glBindTexture(GL_TEXTURE_2D, g_tex[e][z]); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); }      // la TV antes de la VR (v1.49): cuatro partes
    XC(xrReleaseSwapchainImage(p.sc, nullptr)); p.full = true;
}
static void fl_layer(Flat &p, const rx_img *f, const float *hq, XrVector3f head, XrSpace sp, XrCompositionLayerQuad &q)      // derecha y quieta delante de donde se miraba al empezar la carga
{
    if (!p.placed) { float y[4]; q_side(hq, y); float s = 2 * y[1] * y[3], c = 1 - 2 * y[1] * y[1]; p.at.orientation = { 0, y[1], 0, y[3] }; p.at.position = { head.x - 2.6f * s, head.y, head.z - 2.6f * c }; p.placed = true; }
    q = {XR_TYPE_COMPOSITION_LAYER_QUAD}; q.space = sp; q.eyeVisibility = XR_EYE_VISIBILITY_BOTH; q.subImage = {p.sc, {{0, 0}, {FL_W, FL_H}}, 0}; q.pose = p.at; q.size = {3.2f, 3.2f * f->h / f->w};
}
enum { AC_A, AC_B, AC_X, AC_Y, AC_L3, AC_R3, AC_MENU, AC_L2, AC_R2, AC_L1, AC_R1, AC_LJ, AC_RJ, AC_VL, AC_VR, AC_N };
// Malla del borde del area: ocho dibujos fijos (cuatro fuerzas de malla y cuatro de circulo) que se pintan una vez. Sin borde cerca no se entrega ninguna capa: no cuesta nada.
struct Mesh { XrSwapchain sc{}; bool ok = false; };
static constexpr int AR_N = 512;
static void ar_open(Mesh &m, XrSession s)
{
    XrSwapchainCreateInfo si{XR_TYPE_SWAPCHAIN_CREATE_INFO, nullptr, XR_SWAPCHAIN_CREATE_STATIC_IMAGE_BIT, XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_SAMPLED_BIT, GL_SRGB8_ALPHA8, 1, AR_N * 4, AR_N * 2, 1, 1, 1}; if (XR_FAILED(xrCreateSwapchain(s, &si, &m.sc))) return;
    uint32_t n = 0, i = 0; xrEnumerateSwapchainImages(m.sc, 0, &n, nullptr); std::vector<XrSwapchainImageOpenGLESKHR> im(n, {XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_ES_KHR}); if (!n || XR_FAILED(xrEnumerateSwapchainImages(m.sc, n, &n, (XrSwapchainImageBaseHeader *)im.data()))) return;
    std::vector<uint8_t> px((size_t)AR_N * 4 * AR_N * 2 * 4); const uint8_t c[3] = { 0x22, 0xe0, 0xff }; for (int r = 0; r < 2; r++) for (int l = 0; l < 4; l++) area_paint(px.data() + (r * AR_N * AR_N * 4 + l * AR_N) * 4, AR_N * 4, AR_N, l + 1, r == 1, c);
    XrSwapchainImageWaitInfo wi{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO, nullptr, 100000000}; if (XR_FAILED(xrAcquireSwapchainImage(m.sc, nullptr, &i)) || xrWaitSwapchainImage(m.sc, &wi) != XR_SUCCESS) return;
    glBindTexture(GL_TEXTURE_2D, im[i].image); glPixelStorei(GL_UNPACK_ROW_LENGTH, 0); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, AR_N * 4, AR_N * 2, GL_RGBA, GL_UNSIGNED_BYTE, px.data()); glBindTexture(GL_TEXTURE_2D, 0); m.ok = XR_SUCCEEDED(xrReleaseSwapchainImage(m.sc, nullptr));
}
struct Xr {
    bool back = false; XrPosef was{{0, 0, 0, 1}, {0, 0, 0}};      // donde queda el frente nuevo de la Quest visto desde el de antes
    bool full = false;      /* con el menu de Meta abierto los mandos dejan de contar: no es que se hayan ido */ XrAction aim{}, aim2{}; XrSpace hand{}, hand2{}; XrInstance in{}; XrSystemId sys{}; XrSession s{}; XrSpace local{}, view{}, stage{}; XrSwapchain sc[2]{}; std::vector<XrSwapchainImageOpenGLESKHR> im[2]; int w = 1152, h = 1296, W = 1152, H = 1296; bool on = false, focus = false; XrActionSet as{}; XrAction ac[15]{}; bool ready = false, over = false; XrTime moved = 0; bool room = false;      /* la Quest sabe ensenar la habitacion detras */ };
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
    { uint32_t k = 0; XrEnvironmentBlendMode bm[8]; if (XR_SUCCEEDED(xrEnumerateEnvironmentBlendModes(x.in, x.sys, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 8, &k, bm))) for (uint32_t i = 0; i < k; i++) x.room |= bm[i] == XR_ENVIRONMENT_BLEND_MODE_ALPHA_BLEND; LOG("habitacion detras: %d", x.room); }      // como en DepthSurfXR: sin capas de camara, solo la mezcla
    dp = eglGetDisplay(EGL_DEFAULT_DISPLAY); eglInitialize(dp, nullptr, nullptr); EGLint c = 0; const EGLint ca[] = { EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_NONE };
    eglChooseConfig(dp, ca, &cf, 1, &c); const EGLint xa[] = { EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE }, pa[] = { EGL_WIDTH, 16, EGL_HEIGHT, 16, EGL_NONE }; cx = eglCreateContext(dp, cf, EGL_NO_CONTEXT, xa);
    EGLSurface pb = eglCreatePbufferSurface(dp, cf, pa); if (!c || !eglMakeCurrent(dp, pb, pb, cx)) { LOG("EGL %x", eglGetError()); return false; }
    PFN_xrGetOpenGLESGraphicsRequirementsKHR gr = nullptr; xrGetInstanceProcAddr(x.in, "xrGetOpenGLESGraphicsRequirementsKHR", (PFN_xrVoidFunction *)&gr); XrGraphicsRequirementsOpenGLESKHR rq{XR_TYPE_GRAPHICS_REQUIREMENTS_OPENGL_ES_KHR}; if (gr) gr(x.in, x.sys, &rq);
    XrGraphicsBindingOpenGLESAndroidKHR gb{XR_TYPE_GRAPHICS_BINDING_OPENGL_ES_ANDROID_KHR, nullptr, dp, cf, cx}; XrSessionCreateInfo sc{XR_TYPE_SESSION_CREATE_INFO, &gb, 0, x.sys}; if (XR_FAILED(r = xrCreateSession(x.in, &sc, &x.s))) { LOG("xrCreateSession %d", (int)r); return false; }
    XrReferenceSpaceCreateInfo rs{XR_TYPE_REFERENCE_SPACE_CREATE_INFO, nullptr, XR_REFERENCE_SPACE_TYPE_LOCAL, {{0, 0, 0, 1}, {0, 0, 0}}}; XC(xrCreateReferenceSpace(x.s, &rs, &x.local)); rs.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_VIEW; XC(xrCreateReferenceSpace(x.s, &rs, &x.view)); rs.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_STAGE; if (XR_FAILED(xrCreateReferenceSpace(x.s, &rs, &x.stage))) x.stage = XR_NULL_HANDLE;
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
    static const struct { const char *id, *name, *path; XrActionType type; } in[AC_N] = {
        { "a", "Cruz", "right/input/a/click", XR_ACTION_TYPE_BOOLEAN_INPUT }, { "b", "Circulo", "right/input/b/click", XR_ACTION_TYPE_BOOLEAN_INPUT }, { "x", "Cuadrado", "left/input/x/click", XR_ACTION_TYPE_BOOLEAN_INPUT }, { "y", "Triangulo", "left/input/y/click", XR_ACTION_TYPE_BOOLEAN_INPUT },
        { "l3", "L3", "left/input/thumbstick/click", XR_ACTION_TYPE_BOOLEAN_INPUT }, { "r3", "R3", "right/input/thumbstick/click", XR_ACTION_TYPE_BOOLEAN_INPUT }, { "menu", "Options y menu", "left/input/menu/click", XR_ACTION_TYPE_BOOLEAN_INPUT },
        { "l2", "L2", "left/input/trigger/value", XR_ACTION_TYPE_FLOAT_INPUT }, { "r2", "R2", "right/input/trigger/value", XR_ACTION_TYPE_FLOAT_INPUT }, { "l1", "L1", "left/input/squeeze/value", XR_ACTION_TYPE_FLOAT_INPUT }, { "r1", "R1", "right/input/squeeze/value", XR_ACTION_TYPE_FLOAT_INPUT },
        { "lj", "Joystick izquierdo", "left/input/thumbstick", XR_ACTION_TYPE_VECTOR2F_INPUT }, { "rj", "Joystick derecho", "right/input/thumbstick", XR_ACTION_TYPE_VECTOR2F_INPUT }, { "vl", "Vibracion izquierda", "left/output/haptic", XR_ACTION_TYPE_VIBRATION_OUTPUT }, { "vr", "Vibracion derecha", "right/output/haptic", XR_ACTION_TYPE_VIBRATION_OUTPUT } };
    XrActionSuggestedBinding sb[AC_N + 2]; XrPath pr; xrStringToPath(x.in, "/interaction_profiles/oculus/touch_controller", &pr);
    for (int i = 0; i < AC_N; i++) { XrActionCreateInfo an{XR_TYPE_ACTION_CREATE_INFO}; an.actionType = in[i].type; strcpy(an.actionName, in[i].id); strcpy(an.localizedActionName, in[i].name); XC(xrCreateAction(x.as, &an, &x.ac[i])); char q[96]; snprintf(q, sizeof q, "/user/hand/%s", in[i].path); sb[i].action = x.ac[i]; XC(xrStringToPath(x.in, q, &sb[i].binding)); }
    { XrActionCreateInfo an{XR_TYPE_ACTION_CREATE_INFO}; an.actionType = XR_ACTION_TYPE_POSE_INPUT; strcpy(an.actionName, "mano"); strcpy(an.localizedActionName, "Mano derecha"); XC(xrCreateAction(x.as, &an, &x.aim)); sb[AC_N].action = x.aim; XC(xrStringToPath(x.in, "/user/hand/right/input/aim/pose", &sb[AC_N].binding));
      strcpy(an.actionName, "mano_izq"); strcpy(an.localizedActionName, "Mano izquierda"); XC(xrCreateAction(x.as, &an, &x.aim2)); sb[AC_N + 1].action = x.aim2; XC(xrStringToPath(x.in, "/user/hand/left/input/aim/pose", &sb[AC_N + 1].binding)); }
    XrInteractionProfileSuggestedBinding sp{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING, nullptr, pr, AC_N + 2, sb}; XC(xrSuggestInteractionProfileBindings(x.in, &sp));
    XrSessionActionSetsAttachInfo at{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO, nullptr, 1, &x.as}; XC(xrAttachSessionActionSets(x.s, &at)); XrActionSpaceCreateInfo hs{XR_TYPE_ACTION_SPACE_CREATE_INFO, nullptr, x.aim, XR_NULL_PATH, {{0, 0, 0, 1}, {0, 0, 0}}}; XC(xrCreateActionSpace(x.s, &hs, &x.hand)); hs.action = x.aim2; XC(xrCreateActionSpace(x.s, &hs, &x.hand2));
    return true;
}
static bool ac_b(Xr &x, int i) { XrActionStateGetInfo g{XR_TYPE_ACTION_STATE_GET_INFO, nullptr, x.ac[i]}; XrActionStateBoolean s{XR_TYPE_ACTION_STATE_BOOLEAN}; return XR_SUCCEEDED(xrGetActionStateBoolean(x.s, &g, &s)) && s.isActive && s.currentState; }
static float ac_f(Xr &x, int i) { XrActionStateGetInfo g{XR_TYPE_ACTION_STATE_GET_INFO, nullptr, x.ac[i]}; XrActionStateFloat s{XR_TYPE_ACTION_STATE_FLOAT}; return XR_SUCCEEDED(xrGetActionStateFloat(x.s, &g, &s)) && s.isActive ? s.currentState : 0; }
static XrVector2f ac_v(Xr &x, int i) { XrActionStateGetInfo g{XR_TYPE_ACTION_STATE_GET_INFO, nullptr, x.ac[i]}; XrActionStateVector2f s{XR_TYPE_ACTION_STATE_VECTOR2F}; return XR_SUCCEEDED(xrGetActionStateVector2f(x.s, &g, &s)) && s.isActive ? s.currentState : XrVector2f{0, 0}; }
static bool ac_on(Xr &x, int i) { XrActionStateGetInfo g{XR_TYPE_ACTION_STATE_GET_INFO, nullptr, x.ac[i]}; XrActionStateFloat s{XR_TYPE_ACTION_STATE_FLOAT}; return XR_SUCCEEDED(xrGetActionStateFloat(x.s, &g, &s)) && s.isActive; }      // el mando esta conectado
static PadRaw ac_read(Xr &x)
{
    XrActiveActionSet aa{x.as, XR_NULL_PATH}; XrActionsSyncInfo si{XR_TYPE_ACTIONS_SYNC_INFO, nullptr, 1, &aa}; xrSyncActions(x.s, &si); XrVector2f l = ac_v(x, AC_LJ), r = ac_v(x, AC_RJ);
    return { ac_b(x, AC_A), ac_b(x, AC_B), ac_b(x, AC_X), ac_b(x, AC_Y), ac_b(x, AC_L3), ac_b(x, AC_R3), ac_b(x, AC_MENU), ac_f(x, AC_L2), ac_f(x, AC_R2), ac_f(x, AC_L1), ac_f(x, AC_R1), l.x, l.y, r.x, r.y };
}
static uint32_t g_hap_n, g_hap_bad; static int g_hap_err;
static void ac_shake(Xr &x, int hand, float amp, uint64_t t)       // al cambiar y cada 100 ms; cada orden dura 200 ms por si la app se para
{
    static float last[2]; static uint64_t at[2]; if (amp == last[hand] && (amp <= 0 || t - at[hand] < 100000)) return;
    XrHapticActionInfo hi{XR_TYPE_HAPTIC_ACTION_INFO, nullptr, x.ac[AC_VL + hand]}; last[hand] = amp; at[hand] = t; if (amp <= 0) { xrStopHapticFeedback(x.s, &hi); return; }      // g_hap: ordenes y ultimo error, para el registro
    XrHapticVibration v{XR_TYPE_HAPTIC_VIBRATION, nullptr, 200000000, XR_FREQUENCY_UNSPECIFIED, amp > 1 ? 1.f : amp}; XrResult r = xrApplyHapticFeedback(x.s, &hi, (XrHapticBaseHeader *)&v); g_hap_n++; if (r != XR_SUCCESS) { g_hap_bad++; g_hap_err = (int)r; }
}
static void xr_events(Xr &x)
{
    XrEventDataBuffer b{XR_TYPE_EVENT_DATA_BUFFER};
    while (xrPollEvent(x.in, &b) == XR_SUCCESS) {
        if (b.type == XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED) {
            auto st = ((XrEventDataSessionStateChanged *)&b)->state; LOG("estado %d", (int)st); x.focus = st == XR_SESSION_STATE_FOCUSED || st == XR_SESSION_STATE_VISIBLE; x.full = st == XR_SESSION_STATE_FOCUSED;
            if (st == XR_SESSION_STATE_READY) { XrSessionBeginInfo bi{XR_TYPE_SESSION_BEGIN_INFO, nullptr, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO}; XC(xrBeginSession(x.s, &bi)); x.on = true; }
            else if (st == XR_SESSION_STATE_STOPPING) { x.on = false; XC(xrEndSession(x.s)); }
            else if (st == XR_SESSION_STATE_EXITING || st == XR_SESSION_STATE_LOSS_PENDING) x.over = true;
        } else if (b.type == XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING) { auto *c = (XrEventDataReferenceSpaceChangePending *)&b; if (c->referenceSpaceType == XR_REFERENCE_SPACE_TYPE_LOCAL) { x.moved = c->changeTime > 0 ? c->changeTime : 1;
            x.back = c->poseValid; x.was = c->poseInPreviousSpace;
            LOG("la Quest recentro su vista"); } }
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
    wifi_fast(app); snprintf(g_cv.dir, sizeof g_cv.dir, "%s", app->activity->internalDataPath);
    if (!net_open(app->activity->internalDataPath)) LOG("ERROR de red");
    if (!xr_init(app, x, dp, cx, cf)) { LOG("ERROR al iniciar"); ANativeActivity_finish(app->activity); return; }
    gl_init(); static GalGl gg; gg_open(gg); static Gallery gal; { pthread_t h; if (pthread_create(&h, nullptr, cv_loop, nullptr)) LOG("ERROR hilo de portadas"); }
    Panel pan; if (!pn_open(pan, x.s, app->activity->assetManager)) LOG("panel: no disponible"); bool shows = false; uint64_t sp_try = 0; Flat fl; fl_open(fl, x.s); if (!fl.ok) LOG("pantalla plana: no disponible"); Mesh mesh; if (x.stage) ar_open(mesh, x.s); if (!mesh.ok) LOG("malla del area: no disponible"); static Center mid;      // la red ya esta en marcha: la presentacion no retrasa la conexion
    char p[512]; snprintf(p, sizeof p, "%s/medida_%ld.csv", dir ? dir : "/sdcard", (long)time(nullptr)); FILE *csv = fopen(p, "w"); LOG("medida: %s", csv ? p : "NO");
    if (csv) fprintf(csv, "ms,fotograma,cabeza,retraso_ms,nivel,lectura_us,envio_us,juego_us,paquetes,esperados,perdidos_total,recibidos_total,giro_corregido_grados,rellenos,repetidos_total,tarde_total,sin_ensenar_total,realce,refrescos_perdidos,sonido_ms,sonido_huecos,sonido_modo,repartido,cola_us,bordes_guardados,pos_x,pos_y,pos_z\n");
    uint32_t seq = 0, lat = 0, shown = 0, secs = 0, late = 0; uint64_t t0 = now_us(), hold = 0, rep = t0, exit_until = 0; bool have = false; double latsum = 0; uint32_t latn = 0; uint32_t last_fr = 0; double ema = 0;
    while (!app->destroyRequested && !x.over) {
        int ev; android_poll_source *src; while (ALooper_pollOnce(x.on ? 0 : 50, nullptr, &ev, (void **)&src) >= 0) { if (src) src->process(app, src); if (app->destroyRequested) break; }
        xr_events(x); if (!x.on) continue;
        XrFrameState fs{XR_TYPE_FRAME_STATE}; if (XR_FAILED(xrWaitFrame(x.s, nullptr, &fs))) continue; xrBeginFrame(x.s, nullptr);
        uint64_t t = now_us(); XrTime show = fs.predictedDisplayTime;     // mismo reloj que CLOCK_MONOTONIC, en nanosegundos
        // Con imagen del juego, los mandos son de la PS4 y lo nuestro esta en el menu. Sin imagen: A o X, 2 s, salir de la VR (pregunta antes); B o Y, Acerca de.
        static Pad pad; static Before bf; static bool pre = false; const bool play = shows || pre;      // pre: el juego espera en la TV y los mandos ya valen (v1.48)
        static Menu mn; static Tester te; static bool auto_ = [&] { snprintf(p, sizeof p, "%s/probar.txt", app->activity->internalDataPath); return access(p, F_OK) == 0; }(); static bool bwas = false, awas = false; PadRaw in = ac_read(x); cad_pad_pkt pk; bool mopen = pad.open, recenter = false; mn.sharp = g_sharp;
        static bool move_ = [&] { snprintf(p, sizeof p, "%s/sin_movimiento.txt", app->activity->internalDataPath); return mn.move = access(p, F_OK) != 0; }();
        static bool rest_ = [&] { snprintf(p, sizeof p, "%s/sin_descanso.txt", app->activity->internalDataPath); return mn.rest = access(p, F_OK) != 0; }();
        pad.step(in, t, play && x.focus, mn.pads, &pk); if (pad.open && !mopen) { mn.start(); te.on = false; pan.placed = false; LOG("menu"); }
        if (auto_ && shows) { auto_ = false; te = Tester(); te.on = true; pan.placed = false; }      // probar.txt: la prueba de los mandos sale sola con la primera imagen
        if (te.on) { uint32_t o = te.now; te.put(pk); if (te.now != o) LOG("prueba: envia %06x, detectados %d de 20", te.now, te.count()); }
        if (pad.open && pad.nav) {
            int c = mn.step(pad.nav); if (c >= 0) pad.close();
            if (c == MN_CENTER) recenter = true; if (c == MN_TEST) { te = Tester(); te.on = true; } if (c == MN_EXIT) exit_until = t + 1000000;
            LOG("menu: accion %d, nitidez %u, realce %d, sonido %d, mandos %d", c, mn.want, mn.sharp, mn.sound, mn.pads);
        }
        static bool area_ = [&] { snprintf(p, sizeof p, "%s/sin_malla.txt", app->activity->internalDataPath); return mn.area = access(p, F_OK) != 0; }();
        if (mn.area != area_) { area_ = mn.area; snprintf(p, sizeof p, "%s/sin_malla.txt", app->activity->internalDataPath); if (area_) unlink(p); else if (FILE *h = fopen(p, "w")) fclose(h); LOG("malla del area: %d", area_); }
        if (mn.rest != rest_) { rest_ = mn.rest; snprintf(p, sizeof p, "%s/sin_descanso.txt", app->activity->internalDataPath); if (rest_) unlink(p); else if (FILE *h = fopen(p, "w")) fclose(h); }      // se recuerda para la proxima vez
        if (mn.move != move_) { move_ = mn.move; snprintf(p, sizeof p, "%s/sin_movimiento.txt", app->activity->internalDataPath); if (move_) unlink(p); else if (FILE *h = fopen(p, "w")) fclose(h); LOG("mover la cabeza: %d", move_); }
        g_sharp = mn.sharp; const uint32_t want = mn.want; const int smode = mn.sound; const bool ax = in.a || in.x, by = in.b || in.y;
        // Preguntas sin imagen: quitar el seguro (A y otra vez A) o salir de la VR (A 2 s y otra vez A). Se borran solas a los 15 s.
        static uint64_t ask = 0, rearm_until = 0; const uint32_t code = ago(t, g_last_rx) < 3000000 ? (uint32_t)g_code : 0; const bool quest = !play && pan.page == 1 && (code == CS_LOCK || code == CS_VR);
        if (!quest || t > ask + 15000000) ask = 0;
        if (play) hold = 0;
        else if (ask) {
            if (ax && !awas) { if (code == CS_LOCK) rearm_until = t + 1000000; else exit_until = t + 1000000; ask = 0; hold = 0; LOG("confirmado: %s", code == CS_LOCK ? "reactivar" : "salir"); }
            else if (by && !bwas) ask = 0;
        } else if (quest && code == CS_LOCK && ax && !awas && t > rearm_until) { ask = t; hold = 0; }
        else {
            if (ax) { if (!awas) hold = t; if (hold && t - hold > 2000000 && quest && code == CS_VR) { ask = t; hold = 0; } }
            else { if (hold && t - hold < 600000) { if (pan.page == 0) pan.until = 1; else pan.page = 1; } hold = 0; }
            if (by && !bwas && !g_asking) { if (pan.page == 0) pan.until = 1; else pan.page = pan.page < (int)pan.about.size() + 1 ? pan.page + 1 : 1; }
        }
        awas = ax; bwas = by;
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
        // Centrar: desde el menu (o un joystick apretado mientras no hay imagen), o el boton Meta mantenido (entonces la Quest mueve su propio frente y el nuestro vuelve a cero).
        static bool mwas = false; bool mp = recenter || (!play && (in.ls || in.rs));
        static Body body; static bool lwas = false; if (shows && !lwas) body.again(); lwas = shows;      // al empezar la imagen, el centro es donde este la cabeza
        static Safe safe; static bool dark_ = false; if (!shows) dark_ = false; int kept = 0;      // dark_: la ultima imagen es la pantalla de carga (se pone al dibujarla)
        if (mp && !mwas && ok) { safe.mark(mid, body, t, dark_ || !shows); mid.here(hq); body.again(); g_edge[0].ok = g_edge[1].ok = false; fl.placed = pan.placed = gal.placed = false; LOG("vista centrada"); } mwas = mp;
        static Front front; if (ok && x.focus && front.first(mid, hq)) { fl.placed = pan.placed = gal.placed = false; LOG("frente de la app fijado"); }
#define TFXR_FACE mid.ref      // hacia donde salen los paneles y los juegos
        if (x.moved && show >= x.moved && x.back) { safe.mark(mid, body, t, dark_ || !shows); safe.move(&x.was.orientation.x, &x.was.position.x); } else if (x.moved && show >= x.moved) safe.drop();
        if (x.moved && show >= x.moved) { x.moved = 0;
            mid.zero(); body.again(); g_edge[0].ok = g_edge[1].ok = false; fl.placed = pan.placed = gal.placed = false; nh = 0; }
        kept = safe.step(mid, body, &loc.pose.position.x, ok && (loc.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT), dark_, t); if (kept) { g_edge[0].ok = g_edge[1].ok = false; LOG(kept == 1 ? "sin imagen tras centrar: vuelve el centro de antes" : "centrado durante la carga"); } if (kept == 1) fl.placed = pan.placed = gal.placed = false;
        if (ok && lead > 1 && nh >= 5) q_ahead(hist, (float)gap, (float)lead, pq); { float k = 1 / sqrtf(pq[0] * pq[0] + pq[1] * pq[1] + pq[2] * pq[2] + pq[3] * pq[3]); for (float &v : pq) v *= k; }
        const bool there = body.step(mid.ref, &loc.pose.position.x, ok && (loc.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT), mn.move, (float)gap, (float)lead); float at[3]; body.get(at);
        iq_read(dir, t);
        if (ok && x.focus && g_sock >= 0 && g_met) {                       // hasta que la PS4 no contesta no se le manda la cabeza a nadie
            cad_both_pkt both; cad_head_pkt &h = both.h; float gq[4];
            if (front.hold(shows && !dark_, t)) memcpy(pq, mid.ref, sizeof pq);
            mid.send(++seq, pq, gq); pthread_mutex_lock(&g_mx); rx_head(&g_rx, &h, seq, t, gq, (t < exit_until ? CAD_F_EXIT : 0) | (smode < 2 && g_au ? CAD_F_AUDIO : 0) | (smode == 1 && g_au ? CAD_F_MUTE : 0) | (t < rearm_until ? CAD_F_REARM : 0) | CAD_F_GPU | CAD_F_TV | IQ_ASK | want << 4, lat); pthread_mutex_unlock(&g_mx); if (there) { h.flags |= CAD_F_POS; memcpy(h.pos, at, sizeof h.pos); }
            // Las manos, solo si el juego de la PS4 las usa (Farpoint). 40 ms de adelanto: mas haria temblar la punteria.
            if (g_hand && shows && mn.pads && !pad.open && (loc.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT)) {
                for (uint32_t m = 0; m < (g_hand2 ? 2u : 1u); m++) {      // 0 derecha, 1 izquierda
                XrSpaceLocation hl{XR_TYPE_SPACE_LOCATION}; const XrSpaceLocationFlags need = XR_SPACE_LOCATION_ORIENTATION_VALID_BIT | XR_SPACE_LOCATION_POSITION_VALID_BIT; xrLocateSpace(m ? x.hand2 : x.hand, x.local, show + (XrTime)((lead < 0 ? 0 : lead > 40 ? 40 : lead) * 1e6), &hl);
                cad_hand_pkt hp{}; hp.magic = CAD_MAGIC_C; hp.key = CAD_KEY; hp.seq = seq; hp.t_us = t; hp.q[3] = 1; hp.on = m << 1;
                if ((hl.locationFlags & need) == need) { const float hr[4] = { hl.pose.orientation.x, hl.pose.orientation.y, hl.pose.orientation.z, hl.pose.orientation.w }; q_hand(mid.ref, &loc.pose.position.x, hr, &hl.pose.position.x, hp.q, hp.rel); hp.on |= 1; }
                net_to(g_peer, &hp, sizeof hp); }
            }
            // Cabeza y mandos van juntos, y lo mismo se repite 4 ms despues: tantos paquetes como antes, pero si se pierde uno no falta nada.
            static bool sent = false; const uint32_t bn = play || sent ? sizeof both : sizeof h; both.p = pk; net_to(g_peer, &both, bn);
            pthread_mutex_lock(&g_mx); g_copy.b = both; g_copy.n = bn; g_copy.at = t + 4000; pthread_mutex_unlock(&g_mx); sent = play;      // al dejar de valer, uno en blanco
        }
        { pthread_mutex_lock(&g_mx); float vl = g_vib.amp(0, t), vr_ = g_vib.amp(1, t); pthread_mutex_unlock(&g_mx); bool on = play && x.focus && mn.pads && !pad.open; if (te.on) { vl = std::max(vl, pk.l2 / 255.f); vr_ = std::max(vr_, pk.r2 / 255.f); }      // en la prueba, los gatillos hacen vibrar su mando sin pasar por la red
            ac_shake(x, 0, on ? vib_feel(vl) : 0, t); ac_shake(x, 1, on ? vib_feel(vr_) : 0, t); }
        bool fresh = false; uint64_t when = 0; uint32_t lost = 0, got = 0, dup = 0, lat2 = 0, held = 0;
        pthread_mutex_lock(&g_mx); if (g_fresh) { rx_img *q = g_draw; g_draw = g_new; g_new = q; g_fresh = false; fresh = true; when = rx_when(&g_rx, g_draw->headseq); } lost = g_rx.lost; got = g_rx.got; dup = g_rx.dup; lat2 = g_rx.late; held = g_rx.held; pthread_mutex_unlock(&g_mx);
        if (fresh) {
            g_sp.image((uint64_t)g_draw->t0[1] << 32 | g_draw->t0[0], show / 1000); have = true; shown++; const bool flat = g_draw->level == CAD_FLAT; dark_ = flat;
            if (!flat) { float w[4]; mid.got(g_draw->headseq, when != 0, g_draw->q, w); memcpy(g_draw->q, w, sizeof w); }      // del frente del juego al de la sala
            if (!f_etc(g_draw)) g_edge[0].ok = g_edge[1].ok = false;
            if (f_etc(g_draw)) for (int e = 0; e < 2; e++) for (int z = 0; z < 2; z++) {
                if (z == 0) {
                    if (edge_keep(g_edge[e], g_draw->old[e] != 0, t)) { g_kept++; continue; }
                    Edge &b = g_edge[e]; memcpy(b.q, g_draw->q, sizeof b.q); memcpy(b.uv, g_draw->uv + e * 4, sizeof b.uv); b.at = t; b.ok = true;
                }
                const cad_zone *q = &g_draw->g.z[z]; glBindTexture(GL_TEXTURE_2D, g_etc[e][z]); glCompressedTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, q->nx, q->ny, GL_COMPRESSED_RGB8_ETC2, q->nx / 4 * (q->ny / 4) * 8, rx_blk(g_draw, e, z));
            }
            else for (int e = 0; e < (flat && !cad_is_tv(&g_draw->g) ? 1 : 2); e++) for (uint32_t z = 0; z < g_draw->g.nz; z++) { glBindTexture(GL_TEXTURE_2D, g_tex[e][z]); glPixelStorei(GL_UNPACK_ROW_LENGTH, RX_W); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, g_draw->g.z[z].nx, g_draw->g.z[z].ny, GL_RGBA, GL_UNSIGNED_BYTE, g_draw->px[e][z]); }
            glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
            if (flat && fl.ok) fl_draw(fl, g_draw);
            double ms = when ? (show / 1000 - (double)when) / 1000 : 0; if (when) { ema = ema > 0 ? ema * .9 + (ms < 300 ? ms : 300) * .1 : ms; lat = (uint32_t)(ms * 1000); latsum += ms; latn++; }
            float d = 0; for (int i = 0; i < 4; i++) d += hq[i] * g_draw->q[i]; d = fabsf(d) > 1 ? 1 : fabsf(d);
            // Algo mas de una hora imagen a imagen (unos 15 MB); despues, una por segundo: el archivo no crece sin fin.
            static uint32_t rows = 0, row_s = 0; const uint32_t sec = (uint32_t)((t - t0) / 1000000); const bool row = rows < 400000 || sec != row_s; row_s = sec; rows++;
            if (csv && row) fprintf(csv, "%.1f,%u,%u,%.1f,%u,%u,%u,%u,%u,%u,%u,%u,%.2f,%u,%u,%u,%u,%d,%u,%.1f,%u,%d,%u,%u,%u,%.3f,%.3f,%.3f\n", (t - t0) / 1000., g_draw->frame, g_draw->headseq, ms, g_draw->level, g_draw->read_us, g_draw->age_us, g_draw->game_us, g_draw->got, g_draw->want, lost, got, flat ? 0.f : 2 * acosf(d) * 57.29578f, g_draw->fixed, dup, lat2, held, g_sharp, miss, g_sp.floor_ ? (g_sp.want - g_sp.floor_) / 1000. : 0, g_sp.n_gap, smode, (uint32_t)g_spread, g_rx.queue, g_kept, at[0], at[1], at[2]);
            if (last_fr && g_draw->frame - last_fr > 2) late++; last_fr = g_draw->frame;
        }
        bool live = have && ago(t, g_draw->at) < 5000000;      // en un corte se conserva la ultima imagen, girandola: en plena mision no aparece ningun panel
        if (!pan.until && ok && x.focus) pan.until = t + (uint64_t)(atof(pan.k["segundos"].c_str()) * 1e6);
        { const bool w = pre; pre = bf.step(g_met && ago(t, g_last_rx) < 3000000 && g_code == CS_VR && x.room && ok, live, t) && pan.page == 1; if (pre != w) LOG("mandos antes de la VR: %d", pre); }
        if (live || pre) { pan.page = 1; if (!pad.open && !te.on) pan.placed = false; } else if (pan.page == 0 && pan.until && t > pan.until) pan.page = 1;     // si ya hay imagen, la presentacion se corta
        const bool plain = live && g_draw->level == CAD_FLAT, vr = live && !plain; if (!plain) fl.placed = false;
        // Portadas (v1.42): cuando no hay juego en marcha. En cuanto el plugin contesta, se apartan y sigue todo como siempre.
        const bool heard = g_met && ago(t, g_last_rx) < 3000000; g_cv.want = !live && !heard && x.focus; static bool room_ = false; if (live) room_ = false; else if (pre) room_ = true;
        { pthread_mutex_lock(&g_cv.mx); const uint32_t m = g_cv.mask; pthread_mutex_unlock(&g_cv.mx); if (!live) gal.games(m); }
        const bool over_ = heard && gal_over(code);      // v1.44: la VR acabo y el juego sigue abierto en la PS4: vuelven las portadas, en espera
        const bool gal_ = !live && (!heard || over_) && ok && vok && gg.ok && gal.n > 0 && pan.page == 1; static bool gok = false; bool gdim = false; int gbusy = -1, grun = -1;
        static bool closing = false; pthread_mutex_lock(&g_mx); if (live) g_cl.st = CL_NO; const int cl = g_cl.st; pthread_mutex_unlock(&g_mx); { static int cw = CL_NO; if (cl != cw) { cw = cl; LOG("cerrar el juego: paso %d codigo %08x", cl, (unsigned)g_cl.code); } }
        if (gal_) {
            const bool can = over_ && g_wake && cl != CL_GO; const bool asks = cl == CL_ASK; g_asking = asks; if (asks != closing) { closing = asks; gal.hide(); } gal.buttons(asks || can ? 2 : 1);
            if (!gal.placed) gal.place(TFXR_FACE, &loc.pose.position.x);
            room_ = x.room; const XrSpace hs[2] = { x.hand2, x.hand }; const float tr[2] = { in.lt, in.rt };
            for (int h = 0; h < 2; h++) { XrSpaceLocation l{XR_TYPE_SPACE_LOCATION}; const XrSpaceLocationFlags need = XR_SPACE_LOCATION_ORIENTATION_VALID_BIT | XR_SPACE_LOCATION_POSITION_VALID_BIT; const bool on = x.full && hs[h] && XR_SUCCEEDED(xrLocateSpace(hs[h], x.local, show, &l)) && (l.locationFlags & need) == need; gal.set_hand(h, on, &l.pose.orientation.x, &l.pose.position.x, tr[h] > (gal.ray[h].was ? .3f : .6f)); }
            int tick = 0; const float dt = gap > 0 && gap < 100 ? (float)gap / 1000 : .011f; int pick = gal.step(t, dt, x.full && ax && !gok, fabsf(in.lx) > fabsf(in.rx) ? in.lx : in.rx, fabsf(in.ly) > fabsf(in.ry) ? in.ly : in.ry, &tick); if ((over_ || cl != CL_NO) && pick < LZ_N) pick = -1; gg.in = std::min(1.f, gg.in + dt * 3);
            if (tick || pick >= 0) { XrHapticActionInfo hi{XR_TYPE_HAPTIC_ACTION_INFO, nullptr, x.ac[pick >= 0 ? AC_VL + gal.hand : AC_VL + tick - 1]}; XrHapticVibration v{XR_TYPE_HAPTIC_VIBRATION, nullptr, pick >= 0 ? 60000000 : 15000000, XR_FREQUENCY_UNSPECIFIED, pick >= 0 ? .7f : .3f}; xrApplyHapticFeedback(x.s, &hi, (XrHapticBaseHeader *)&v); }
            pthread_mutex_lock(&g_mx); if (pick >= 0 && pick < LZ_N) g_lz.choose(pick, t); const Launch lz = g_lz; pthread_mutex_unlock(&g_mx); if (asks && (pick >= GAL_EXIT || by)) { pthread_mutex_lock(&g_mx); if (pick == GAL_EXIT) g_cl.yes(t); else g_cl.no(); pthread_mutex_unlock(&g_mx); } else if (pick == GAL_TWO) { pthread_mutex_lock(&g_mx); g_cl.ask(t); pthread_mutex_unlock(&g_mx); } else if (pick == GAL_EXIT) { LOG("cerrar la app"); if (XR_FAILED(xrRequestExitSession(x.s))) x.over = true; } else if (pick >= 0) LOG("elegido %s: estado %d", lz_games[pick].title, lz.st);
            static int lst = -1; if (lz.st != lst) { lst = lz.st; LOG("lanzador: estado %d codigo %08x", lz.st, (unsigned)lz.code); }
            char s_[160]; bool bad; static uint64_t mute = 0; if (lz.up(t) || over_ || cl != CL_NO) mute = 0; else if (!mute) mute = t; grun = over_ || cl != CL_NO ? gal_running(g_rsv, g_picked) : -1; gg_status(lz, mute && t - mute > 8000000, s_, sizeof s_, &bad); if (over_) bad = gal_over_text(code, g_wake, grun, s_, sizeof s_); if (cl != CL_NO) { bad = cl == CL_FAIL; snprintf(s_, sizeof s_, "%s", cl == CL_ASK ? TX_G_ASK : cl == CL_GO ? TX_G_ENDING : TX_G_ENDFAIL); } gg_load(gg, env); gg_say(gg, env, s_, bad); gdim = over_ || cl != CL_NO || !lz.up(t); gbusy = over_ ? -1 : lz.st == GS_OPENING || lz.st == GS_OPENED ? lz.game : -1;
            gg_btn(gg.quit, gg.sq, env, asks ? TX_G_ASK_YES : TX_G_EXIT, true); if (gal.nb == 2) gg_btn(gg.two, gg.s2, env, asks ? TX_G_ASK_NO : TX_G_END, false);
            for (int k = 0; k < gal.n; k++) if (!gg.name[gal.idx[k]]) { gg.name[gal.idx[k]] = gg_text(env, lz_games[gal.idx[k]].name, "", 0xfff2f6ff); break; }
        } else { g_asking = false; gal.hide(); gg.in = 0; if (live) gal.placed = false; }
        gok = ax;
        shows = live; XrCompositionLayerQuad quad; bool panel = plain ? fl.ok && fl.full && ok : !live && !pre && !gal_ && ok && pn_layer(pan, env, g_sock < 0 || !g_net ? 2 : !(ago(t, g_last_rx) < 3000000 && g_met) ? (t - t0 > 15000000) << 21 : 1 | (int)code << 2 | (code == CS_COUNT ? std::min((int)g_wait, 4095) : 0) << 8 | (ask != 0) << 20, TFXR_FACE, loc.pose.position, x.local, quad); const rx_img *f = g_draw; if (plain && panel) fl_layer(fl, f, TFXR_FACE, loc.pose.position, x.local, quad);
        XrCompositionLayerQuad mq; const bool menu = (live || pre) && ok && (pad.open ? pn_layer(pan, env, 0, hq, loc.pose.position, x.local, mq, &mn) : te.on && pn_layer(pan, env, 0, hq, loc.pose.position, x.local, mq, nullptr, &te, t)); if ((live || pre) && pad.open && !pan.ok) pad.close();      // sin panel no hay menu: no se queda el juego sin mando
        // Recordatorio de descanso: una tira arriba, 8 s, al cumplir cada hora de VR. No para el juego ni quita los mandos, y se apaga en el menu.
        static uint64_t note_at = 0; static char note[64]; static uint32_t hour = 0; { const uint32_t s_ = code == CS_VR ? (uint32_t)g_played : 0; mn.mins = (int)(s_ / 60); if (s_ / 3600 < hour || !s_) hour = s_ / 3600;
            if (s_ / 3600 > hour && vr && !menu) { hour = s_ / 3600; if (mn.rest) { snprintf(note, sizeof note, TX_REST, (int)hour); note_at = t; LOG("descanso: %u h", hour); } } }
        { static PadLost pl_; const bool c_[2] = { ac_on(x, AC_L2), ac_on(x, AC_R2) }; if (x.full) if (const int w = pl_.step(c_, in, t, vr && !menu && mn.pads)) { snprintf(note, sizeof note, "%s", w == 1 ? TX_PAD_L : w == 2 ? TX_PAD_R : TX_PAD_LR); note_at = t; LOG("mando sin conexion: %d", w); } }
        { static bool w = false; if (pre && !w) { snprintf(note, sizeof note, "%s", TX_BEFORE); note_at = t; } if (!pre && w && !strcmp(note, TX_BEFORE)) note_at = 0; w = pre; }
        { static Before b; static bool w = false; const bool on = b.step(plain && cad_is_tv(&g_draw->g), false, t); if (on && !w && !menu) { snprintf(note, sizeof note, "%s", TX_TV); note_at = t; LOG("la TV en la Quest: %u imagenes", g_rx.frames); } if (!on && w && !strcmp(note, TX_TV)) note_at = 0; w = on; }
        if (kept == 1) { snprintf(note, sizeof note, "%s", TX_NOCENTER); note_at = t; }
        const bool tip = note_at && t - note_at < 8000000 && (live || pre) && ok && !menu && pn_layer(pan, env, 0, hq, loc.pose.position, x.view, mq, nullptr, nullptr, 0, note);
        // Malla del borde: se mira donde estan la cabeza y los mandos respecto al suelo de la Quest. El rectangulo libre se vuelve a pedir cada 3 s, por si cambia.
        static Area area; AreaQuad aq[5]; XrCompositionLayerQuad al[5]; int na = 0;
        if (mesh.ok) {
            static uint64_t asked = 0; if (!asked || t - asked > 3000000) { XrExtent2Df b{}; const XrResult r = xrGetReferenceSpaceBoundsRect(x.s, XR_REFERENCE_SPACE_TYPE_STAGE, &b); const bool was = area.room; area.size(r == XR_SUCCESS ? b.width : 0, r == XR_SUCCESS ? b.height : 0); if (!asked || was != area.room) LOG("area: %s, la Quest da %.2f x %.2f m (%d)", area.room ? "habitacion" : "circulo", b.width, b.height, (int)r); asked = t; }
            float ap[3][3] = {}; bool ah[3] = {}; const XrSpace sp[3] = { x.view, x.hand, x.hand2 };
            for (int i = 0; i < 3; i++) if (sp[i]) { XrSpaceLocation l{XR_TYPE_SPACE_LOCATION}; if (XR_SUCCEEDED(xrLocateSpace(sp[i], x.stage, show, &l)) && (l.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT)) { ah[i] = true; memcpy(ap[i], &l.pose.position.x, sizeof ap[i]); } }
            XrSpaceLocation o{XR_TYPE_SPACE_LOCATION}; if (body.set && XR_SUCCEEDED(xrLocateSpace(x.local, x.stage, show, &o)) && (o.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT) && (o.locationFlags & XR_SPACE_LOCATION_ORIENTATION_VALID_BIT)) {      // el centro de la vista, llevado al suelo
                const float q_[4] = { o.pose.orientation.x, o.pose.orientation.y, o.pose.orientation.z, o.pose.orientation.w }, i_[4] = { -q_[0], -q_[1], -q_[2], q_[3] }, w_[4] = { body.at[0], body.at[1], body.at[2], 0 }; float a_[4], b_[4]; q_mul(q_, w_, a_); q_mul(a_, i_, b_); area.center(b_[0] + o.pose.position.x, b_[2] + o.pose.position.z); }
            na = area.step(ap, ah, (float)(gap / 1000), mn.area && live && ok, aq);
            for (int i = 0; i < na; i++) { const AreaQuad &a = aq[i]; al[i] = {XR_TYPE_COMPOSITION_LAYER_QUAD}; al[i].layerFlags = XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT | XR_COMPOSITION_LAYER_UNPREMULTIPLIED_ALPHA_BIT; al[i].space = x.stage; al[i].eyeVisibility = XR_EYE_VISIBILITY_BOTH; al[i].subImage = {mesh.sc, {{(a.lvl - 1) * AR_N, a.ring ? AR_N : 0}, {AR_N, AR_N}}, 0}; al[i].pose = {{a.q[0], a.q[1], a.q[2], a.q[3]}, {a.p[0], a.p[1], a.p[2]}}; al[i].size = {a.w, a.h}; }
            static bool near_ = false; if ((na > 0) != near_) { near_ = na > 0; LOG("malla del area: %s", near_ ? "aparece" : "se quita"); }
        }
        XrCompositionLayerProjectionView pv[2]; XrCompositionLayerProjection pl{XR_TYPE_COMPOSITION_LAYER_PROJECTION}; const XrCompositionLayerBaseHeader *ly = (XrCompositionLayerBaseHeader *)&pl;
        const float *q = vr ? f->q : hq; float n = 1.f / sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
        const int vw_ = g_sharp ? x.W : x.w, vh_ = g_sharp ? x.H : x.h;
        for (int e = 0; e < 2; e++) {
            uint32_t i = 0; XC(xrAcquireSwapchainImage(x.sc[e], nullptr, &i)); XrSwapchainImageWaitInfo wi{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO, nullptr, 100000000}; XC(xrWaitSwapchainImage(x.sc[e], &wi));
            glBindFramebuffer(GL_FRAMEBUFFER, g_fbo); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, x.im[e][i].image, 0); glViewport(0, 0, vw_, vh_); glDisable(GL_CULL_FACE); glDisable(GL_BLEND); glDisable(GL_DEPTH_TEST); glDisable(GL_SCISSOR_TEST); glClearColor(0, 0, 0, room_ ? 0 : 1); glClear(GL_COLOR_BUFFER_BIT); glUseProgram(g_prog);
            bool mine = vr && vok && mode >= 3; float uv[4] = { .41862f, .39592f, e ? .49454f : .50546f, .5f }; if (vr) memcpy(uv, f->uv + e * 4, sizeof uv);
            const float ft[4] = { (0 - uv[2]) / uv[0], (1 - uv[2]) / uv[0], -(1 - uv[3]) / uv[1], uv[3] / uv[1] }, one[4] = { 0, 0, 0, 1 }, *vq = &vw[e].pose.orientation.x, vt[4] = { tanf(vw[e].fov.angleLeft), tanf(vw[e].fov.angleRight), tanf(vw[e].fov.angleDown), tanf(vw[e].fov.angleUp) };
            if (mine) draw_warp(f, e, vt, mode == 4 ? one : q, vq, uv, mode == 4, mc[mode]);
            else if (vr && mode == 2) draw_warp(f, e, ft, one, q, uv, true, mc[mode]);
            else if (vr) for (uint32_t z = 0; z < f->g.nz; z++) draw_zone(f, e, (int)z);
            else if (gal_) gg_draw(gg, gal, vt, vq, &vw[e].pose.position.x, (double)(t - t0) * 1e-6, gdim, gbusy, grun);
            else if (!panel && !room_) { glUniform4f(u_r, .3f, .3f, .7f, .7f); bool up = ago(t, g_last_rx) < 1500000; if (g_sock < 0 || !g_net) glUniform4f(u_m, 1.f, .2f, .2f, 1); else glUniform4f(u_m, up ? .2f : .6f, up ? .7f : .6f, up ? 1.f : .6f, 1); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); }   // rojo: sin red; gris: esperando a la PS4; azul: hay senal sin imagen
#ifdef DIAG
            if (vr && mode < 2) { glEnable(GL_SCISSOR_TEST); glScissor((int)(x.w * .48f), (int)(x.h * .60f), (int)(x.w * .04f), (int)(x.h * .04f)); glClearColor(mc[mode][0], mc[mode][1], mc[mode][2], 1); glClear(GL_COLOR_BUFFER_BIT); glDisable(GL_SCISSOR_TEST); }
#endif
            XC(xrReleaseSwapchainImage(x.sc[e], nullptr));
            pv[e] = {XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}; pv[e].pose.orientation = { q[0] * n, q[1] * n, q[2] * n, q[3] * n };
            XrVector3f o = turn(q, e ? .0315f : -.0315f); pv[e].pose.position = { loc.pose.position.x + o.x, loc.pose.position.y + o.y, loc.pose.position.z + o.z };
            pv[e].fov = { atanf((0 - uv[2]) / uv[0]), atanf((1 - uv[2]) / uv[0]), atanf(uv[3] / uv[1]), atanf(-(1 - uv[3]) / uv[1]) };
            if (mine || gal_) { pv[e].pose = vw[e].pose; pv[e].fov = vw[e].fov; }
            pv[e].subImage = { x.sc[e], { {0, 0}, {vw_, vh_} }, 0 };
        }
#ifdef DIAG
        static FILE *dg = nullptr; if (!dg) { snprintf(p, sizeof p, "%s/diag.csv", dir ? dir : ""); dg = fopen(p, "w"); } if (dg) fprintf(dg, "%.2f,%d,%u,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n", (t - t0) / 1000., mode, f->frame, hq[0], hq[1], hq[2], hq[3], q[0], q[1], q[2], q[3]);
#endif
        pl.layerFlags = room_ ? XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT : 0; pl.space = x.local; pl.viewCount = 2; pl.views = pv; const XrCompositionLayerBaseHeader *lys[8] = { ly, (const XrCompositionLayerBaseHeader *)&quad }; uint32_t nl = panel ? 2 : 1; for (int i = 0; i < na; i++) lys[nl++] = (const XrCompositionLayerBaseHeader *)&al[i]; if (menu || tip) lys[nl++] = (const XrCompositionLayerBaseHeader *)&mq; XrFrameEndInfo fe{XR_TYPE_FRAME_END_INFO, nullptr, show, room_ ? XR_ENVIRONMENT_BLEND_MODE_ALPHA_BLEND : XR_ENVIRONMENT_BLEND_MODE_OPAQUE, ok && fs.shouldRender ? nl : 0u, lys}; XC(xrEndFrame(x.s, &fe));
        if (t - rep > 2000000) { static uint32_t hp = 0; pthread_mutex_lock(&g_mx); int t0_ = g_vib.top[0], t1_ = g_vib.top[1]; uint32_t vg = g_vib.got; g_vib.top[0] = g_vib.top[1] = 0; pthread_mutex_unlock(&g_mx);
            if (t0_ || t1_ || g_hap_n != hp) { hp = g_hap_n; LOG("vibracion: fuerza maxima grande %d pequena %d de 255, recibidas %u, ordenes a los mandos %u, rechazadas %u (ultimo error %d)", t0_, t1_, vg, g_hap_n, g_hap_bad, g_hap_err); }
            LOG("img/s %.1f retraso %.0f ms nivel %u perdidos %u de %u saltos %u refrescos perdidos %u realce %d juego %u us lectura %u us sonido: %u paquetes, espera %.0f ms, huecos %u, saltos %u, velocidad %.4f; pedidos %u, recuperados %u, incompletas %u de %u", shown * 1e6 / (t - rep), latn ? latsum / latn : 0, live ? f->level : 0, lost, lost + got, late, miss, g_sharp, f->game_us, f->read_us, g_sp.n_pk, g_sp.floor_ ? (g_sp.want - g_sp.floor_) / 1000. : 0, g_sp.n_gap, g_sp.n_jump, g_sp.rate, g_rx.asked, g_rx.saved, g_rx.partial, g_rx.frames);
            pthread_mutex_lock(&g_mx); { static uint64_t u0, n0; const uint64_t n = g_iqn - n0; LOG("iq perfil %u: descomprimir %.1f us por paquete (peor %u), %llu paquetes, rehechos con paridad %u, suma mal %u, pedidos %u", g_prof, n ? (double)(g_iqus - u0) / (double)n : 0., g_iqmax, (unsigned long long)n, g_rx.iqfix, g_rx.iqbad, g_rx.asked); u0 = g_iqus; n0 = g_iqn; g_iqmax = 0; } pthread_mutex_unlock(&g_mx);
            shown = 0; latsum = 0; latn = 0; rep = t; if (csv && ++secs % 2 == 0) fflush(csv); }
    }
    sp_close(); g_run = false; if (csv) fclose(csv); LOG("fin"); ANativeActivity_finish(app->activity);
    while (!app->destroyRequested) { int ev; android_poll_source *src; if (ALooper_pollOnce(100, nullptr, &ev, (void **)&src) >= 0 && src) src->process(app, src); }
    exit(0);
}
