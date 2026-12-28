// TwinFrameXR. Copyright (C) 2026 OneLunchMan. SPDX-License-Identifier: GPL-3.0-only
// camhead.h: camara fingida y cabeza simulada, v1.23, T2l. Lo incluye hookslots.h tras vrmode.h.
//
// A. Mientras se finge, IsAttached, Open, SetConfig, SetVideoSync, Start, GetFrameData, Stop y Close NO llegan a la
//    real: hay una sola camara fingida, con su estado, asi que no se acumulan aperturas. Vencido el plazo, lo que use
//    el identificador fingido se sigue contestando aqui (camara desconectada; cerrar, 0) y lo demas es real.
//    Si el juego pide imagenes recibe un fotograma vacio (ceros) de 1280x800 por ojo, en memoria legible por la GPU. Si no
//    se consigue esa memoria: sin imagen (estado -1 y "ocupada"), nunca un puntero que la GPU no pueda leer.
//    Con camara fingida, GpuSubmit, GpuWait y CpuProcess tampoco llegan a la real: el seguimiento de Sony no debe
//    procesar en la GPU una imagen que no viene de una camara.
// B. Desde el principio (v1.23) el seguimiento del visor contesta una cabeza quieta mirando al frente y, cuando lo pide
//    eyecap.h, girada 20 grados a la derecha en 4 s. Solo si la real dice "no registrado" (0x81260803, visto en T2i-T2k).
//
// Estructuras: shadPS4 camera.h y vr_tracker.h, y Ghost VR psvr1.h (coinciden en tamanos y posiciones: fotograma de
// camara 584 bytes, resultado de seguimiento 1520). Ejes: x derecha, y arriba, z alejandose de la camara (Ghost VR).
#pragma once
#define CAM_H          0x100         // propio: la real numera desde 1 y no pasa de unas 110 (T2j)
#define CAM_E_PARAM    0x802e0000u
#define CAM_E_NOT_OPEN 0x802e0004u
#define CAM_E_NOT_START 0x802e0006u
#define CAM_E_BUSY     0x802e000cu
#define CAM_E_GONE     0x802e0010u   // no conectada: lo que dio la real en T2i y T2j
#define TRK_E_NODEV    0x81260803u
#define TRK_E_ARG      0x81260806u
#define CAM_W 1280u
#define CAM_HT 800u
#define CAM_IMG (CAM_W * CAM_HT * 2)
#define ET_QUIET   5000000ull        // sin fotogramas de tamano real, o dos ventanas, en este tiempo

enum { OB_CAM_CLOSE = 2, OB_CAM_START = 5, OB_CAM_STOP = 6, OB_CAM_FRAME = 42, OB_CAM_CONFIG = 43, OB_CAM_SYNC = 44,
       OB_TRK_CPU = 46, OB_TRK_RESULT = 48, OB_TRK_SUBMIT = 50, OB_TRK_WAIT = 51, OB_TRK_SENSOR = 59 };

static volatile int32_t  cam_refs;           // aperturas fingidas sin cerrar
static volatile int32_t  cam_real;           // aperturas reales vivas (de antes de fingir)
static volatile uint32_t cam_on, cam_ever, cam_held, cam_opens, cam_configs, cam_starts, cam_frames, cam_noimg, cam_closes, cam_trk;
static volatile uint32_t cam_fmt[2][4];
static volatile uint32_t cam_fps = 60;
static volatile uint64_t cam_t0, cam_img, cam_last;
static volatile uint32_t head_n, head_sensor;

static bool cam_line(hs_txt *x, int k)       // 3 lineas de detalle por funcion
{
    static volatile uint32_t n[8];
    if (__atomic_load_n(&n[k], __ATOMIC_RELAXED) >= 3 || __atomic_add_fetch(&n[k], 1, __ATOMIC_RELAXED) > 3) return false;
    x->n = 0; tx_t(x, hs.now_us()); tx_s(x, "CAMARA FINGIDA ");
    return true;
}
static void cam_end(hs_txt *x) { tx_ph(x); tx_c(x, '\n'); hs.emit_now(x->b, x->n); }

static uint32_t cam_size(uint32_t f, uint32_t level)    // 0 = nivel sin usar
{
    uint32_t n = (CAM_W >> level) * (CAM_HT >> level);
    if (level == 0) return f == 0 || f == 1 ? n * 2 : f == 2 ? n : 0;   // YUV422, RAW16, RAW8
    return f == 0 || f == 3 ? n * 2 : f == 4 ? n : 0;                  // YUV422, Y16, Y8
}

static uint32_t cam_config(uint64_t p)
{
    if (!vr_can(p, 104, VR_RD, NULL)) return CAM_E_PARAM;
    const uint32_t *w = (const uint32_t *)p;      // tamano, tipo, 2 x {4 formatos, resolucion, ritmo, ancho, alto, reservado, opcion}
    static const uint8_t base[5][2] = { { 0, 1 }, { 0, 0 }, { 0, 0 }, { 1, 1 }, { 0, 1 } }, scale[5] = { 4, 0, 4, 0, 0 };   // shadPS4
    uint32_t type = w[1];
    if (!((type >= 1 && type <= 5) || type == 0x10)) return CAM_E_PARAM;
    for (int d = 0; d < 2; d++) for (int l = 0; l < 4; l++)
        cam_fmt[d][l] = type == 0x10 ? w[2 + d * 12 + l] : l ? scale[type - 1] : base[type - 1][d];
    uint32_t fps = type == 0x10 ? w[2 + 5] : 60;
    cam_fps = fps >= 7 && fps <= 240 ? fps : 60;
    cam_configs++;
    hs_txt x;
    if (cam_line(&x, 0)) {
        tx_s(&x, "pide configurar: tamano_estructura="); tx_u(&x, w[0]); tx_s(&x, w[0] == 104 ? "" : "(DISTINTO del esperado, 104)");
        tx_s(&x, " tipo="); tx_x(&x, type);
        for (int d = 0; d < 2; d++) { tx_s(&x, d ? " formatos_der=" : " formatos_izq="); for (int l = 0; l < 4; l++) { if (l) tx_c(&x, ','); tx_u(&x, cam_fmt[d][l]); } }
        tx_s(&x, " por_segundo="); tx_u(&x, cam_fps); cam_end(&x);
    }
    return 0;
}

static uint32_t cam_frame(uint64_t p)
{
    if (!vr_can(p, 240, HS_W, NULL)) return CAM_E_PARAM;
    uint32_t *w = (uint32_t *)p, size = w[0], mode = w[1];
    if (size < 240 || size > 584 || (size & 3) || !vr_can(p, size, HS_W, NULL)) return CAM_E_PARAM;
    uint64_t img = cam_img, per = 1000000 / cam_fps, t = hs.now_us();
    uint32_t *end = (uint32_t *)(p + size);
    hs_txt x;
    bool say = cam_line(&x, 2);
    if (say) { tx_s(&x, "pide imagen: tamano_estructura="); tx_u(&x, size); tx_s(&x, " modo="); tx_x(&x, mode); }
    if (!img) {                                   // sin memoria para la GPU: como una camara que aun no tiene imagen
        w[58] = w[59] = 0xffffffffu; cam_noimg++;
        if (say) { tx_s(&x, " -> SIN IMAGEN (no hay memoria para la GPU)"); cam_end(&x); }
        hs.sleep_us((uint32_t)per);
        return CAM_E_BUSY;
    }
    // Ritmo de camara: el modo con bit 0 espera a la siguiente; en modo 0, solo quien ya tiene la ultima (Ghost VR).
    uint64_t n = (t - cam_t0) / per + 1;
    if ((mode & 1) || (mode == 0 && n <= cam_last)) {
        uint64_t next = cam_t0 + n * per;
        if (next > t) hs.sleep_us((uint32_t)(next - t));
        n++;
    }
    cam_last = n;
    uint64_t ts = cam_t0 + (n - 1) * per;
    for (uint32_t *q = w + 2; q < end; q++) *q = 0;
    #define PUT(i, v) do { if (w + (i) < end) w[i] = (uint32_t)(v); } while (0)
    for (int d = 0; d < 2; d++) {
        for (int l = 0; l < 4; l++) {
            int k = d * 4 + l; uint32_t s = cam_size(cam_fmt[d][l], (uint32_t)l);
            PUT(61 + k, cam_fmt[d][l]);
            if (!s) continue;
            PUT(2 + k * 4 + 2, CAM_W >> l); PUT(2 + k * 4 + 3, CAM_HT >> l);
            PUT(34 + k * 2, img); PUT(35 + k * 2, img >> 32);
            PUT(50 + k, s);
            PUT(130 + k * 2, img); PUT(131 + k * 2, img >> 32);
        }
        PUT(58 + d, 1);
        PUT(70 + d * 2, n); PUT(71 + d * 2, n >> 32);
        PUT(74 + d * 2, ts); PUT(75 + d * 2, ts >> 32);
        PUT(78 + d, ts);
    }
    PUT(111, 0x3f800000u);                         // aceleracion y = 1 g: camara nivelada
    PUT(114, n); PUT(115, n >> 32);
    #undef PUT
    cam_frames++;
    if (say) { tx_s(&x, " -> fotograma vacio (ceros) "); tx_u(&x, n); cam_end(&x); }
    return 0;
}

// true = contestado aqui, sin llamar a la real.
static bool cam_before(int o, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t *r)
{
    bool in = hs_faking(), mine = cam_refs > 0 && (int32_t)a1 == CAM_H;
    uint32_t v = 0;
    hs_txt x;
    switch (o) {
    case 0:
        if (!in || (uint32_t)a1 != 0) return false;
        *r = 1; return true;
    case OB_CAM_OPEN:
        if (!in) return false;
        cam_held++; __atomic_add_fetch(&vr_cams, 1, __ATOMIC_RELAXED); if (hs_count(&hs_b_cam, hs.now_us()) > VR_MAX_CAM) __atomic_store_n(&vr_cam_over, 1, __ATOMIC_RELEASE);
        if ((uint32_t)a2 || (uint32_t)a3) { *r = CAM_E_PARAM; return true; }
        __atomic_add_fetch(&cam_refs, 1, __ATOMIC_SEQ_CST); cam_ever = 1; cam_opens++;
        *r = CAM_H; return true;
    case OB_CAM_CLOSE: case OB_CAM_STOP: case OB_CAM_START: case OB_CAM_FRAME: case OB_CAM_CONFIG: case OB_CAM_SYNC:
        if (!mine && (!in || cam_real > 0)) return false;
        cam_held++;
        if (!mine) { *r = cam_refs > 0 ? CAM_E_PARAM : CAM_E_NOT_OPEN; return true; }
        if (o == OB_CAM_CLOSE) {
            cam_closes++;
            __atomic_sub_fetch(&cam_refs, 1, __ATOMIC_SEQ_CST); cam_on = 0;
        } else if (o == OB_CAM_STOP) cam_on = 0;
        else if (!in) { if (o == OB_CAM_FRAME) hs.sleep_us(16683); v = CAM_E_GONE; }   // la espera evita un bucle sin freno
        else if (o == OB_CAM_CONFIG) v = cam_config(a2);
        else if (o == OB_CAM_SYNC) v = a2 ? 0 : CAM_E_PARAM;
        else if (o == OB_CAM_FRAME) v = cam_on ? cam_frame(a2) : CAM_E_NOT_START;
        else if (!vr_can(a2, 12, VR_RD, NULL)) v = CAM_E_PARAM;
        else {
            const uint32_t *w = (const uint32_t *)a2;    // tamano, niveles izq y der
            if (!cam_img) { static volatile uint32_t one; if (!__atomic_exchange_n(&one, 1, __ATOMIC_SEQ_CST) && hs.gpu_mem) cam_img = hs.gpu_mem(CAM_IMG); }
            if (!cam_on) { cam_t0 = hs.now_us(); cam_last = 0; }
            cam_on = 1; cam_starts++;
            if (cam_line(&x, 1)) {
                tx_s(&x, "pide iniciar: tamano_estructura="); tx_u(&x, w[0]); tx_s(&x, " niveles="); tx_x(&x, w[1]); tx_c(&x, '/'); tx_x(&x, w[2]);
                tx_s(&x, cam_img ? " memoria_de_imagen=SI" : " memoria_de_imagen=NO"); cam_end(&x);
            }
        }
        *r = v; return true;
    case OB_TRK_SUBMIT: case OB_TRK_WAIT: case OB_TRK_CPU:
        if (!(in && cam_ever) && !cam_trk) return false;   // empezado un trabajo fingido, su espera tambien lo es
        cam_trk++;
        if (cam_line(&x, o == OB_TRK_SUBMIT ? 3 : o == OB_TRK_WAIT ? 4 : 5)) {
            tx_s(&x, o == OB_TRK_SUBMIT ? "el juego entrega la imagen al seguimiento (no llega a la GPU)" : o == OB_TRK_WAIT ? "el juego espera al seguimiento" : "el juego procesa el seguimiento");
            if (vr_can(a1, 20, VR_RD, NULL)) { tx_s(&x, " parametros="); for (int i = 0; i < 5; i++) { if (i) tx_c(&x, ','); tx_x(&x, ((const uint32_t *)a1)[i]); } }
            cam_end(&x);
        }
        *r = a1 ? 0 : TRK_E_ARG; return true;
    default: return false;
    }
}
// Tras la real: solo cuenta cuantas camaras suyas hay abiertas.
static void cam_after(int o, uint64_t r)
{
    if ((int32_t)r < 0) return;
    if (o == OB_CAM_OPEN) __atomic_add_fetch(&cam_real, 1, __ATOMIC_SEQ_CST);
    if (o == OB_CAM_CLOSE && cam_real > 0) __atomic_sub_fetch(&cam_real, 1, __ATOMIC_SEQ_CST);
}

// --- cabeza -------------------------------------------------------------------------
#define ROT_DEG 20.f                 // a la derecha: angulo negativo (x derecha, y arriba, se mira hacia -z)
static float rot_yaw(uint64_t at) { return -ROT_DEG * md_turn(at); }   // grados; 15 por segundo como mucho
static float rot_sin(float x) { float q = x * x; return x * (1.f - q / 6.f * (1.f - q / 20.f * (1.f - q / 42.f))); }
static float rot_cos(float x) { float q = x * x; return 1.f - q / 2.f * (1.f - q / 12.f * (1.f - q / 30.f * (1.f - q / 56.f))); }
// Posicion x,y,z y giro x,y,z,w de un punto situado ex metros a la derecha del centro de la cabeza.
static __attribute__((unused)) void rot_pose(float yaw, float ex, float *o)
{
    float a = yaw * 0.01745329252f;
    o[0] = ex * rot_cos(a); o[1] = 0.f; o[2] = 1.5f - ex * rot_sin(a);
    o[3] = 0.f; o[4] = rot_sin(a / 2); o[5] = 0.f; o[6] = rot_cos(a / 2);
}
static bool head_fake(int o, uint64_t r, uint64_t p, uint64_t out)
{
    int32_t h = __atomic_load_n(&hs_handle, __ATOMIC_SEQ_CST);
    if ((uint32_t)r != TRK_E_NODEV || h < 0 || !hs_faking()) return false;
    if (o == OB_TRK_SENSOR) { __atomic_add_fetch(&head_sensor, 1, __ATOMIC_RELAXED); return true; }
    if (!vr_can(p, 56, VR_RD, NULL) || !hs_can_write(out, 1520)) return false;
    const uint32_t *q = (const uint32_t *)p;
    if ((int32_t)q[1] != h) return false;                                // solo el visor, nunca un mando
    uint32_t *w = (uint32_t *)out; uint64_t t = hs.now_us(), pt = *(const uint64_t *)(p + 16), at = pt ? pt : t;
    uint32_t frame = q[9];
    for (int i = 0; i < 380; i++) w[i] = 0;
    float *f = (float *)out, yaw = rot_yaw(at);
    w[0] = (uint32_t)h; w[1] = 1;                                        // conectado
    w[4] = (uint32_t)at; w[5] = (uint32_t)(at >> 32); w[6] = (uint32_t)t; w[7] = (uint32_t)(t >> 32);
    w[13] = 1; w[14] = 9; w[15] = 9;                                     // siguiendo; posicion y giro con calidad completa
    f[31] = 1.f;                                                         // camara nivelada
    static const float ex[4] = { 0.f, -0.0315f, 0.0315f, 0.f };          // visor, ojo izquierdo, ojo derecho, cabeza
#ifdef CADENA
    (void)yaw; cad_pose(t, f + 32, ex, 4, 16);                           // la cabeza de la Quest, o al frente si no llega
#else
    for (int i = 0; i < 4; i++) { float *k = f + 32 + i * 16, q7[7]; rot_pose(yaw, ex[i], q7); for (int j = 0; j < 7; j++) k[j < 3 ? j : j + 1] = q7[j]; }
#endif
    w[96] = 1; w[100] = (uint32_t)t; w[101] = (uint32_t)(t >> 32);
    w[112] = frame;
    if (__atomic_add_fetch(&head_n, 1, __ATOMIC_RELAXED) <= 3) {
        hs_txt x; x.n = 0; tx_t(&x, t); tx_s(&x, "CABEZA entregada: tamano="); tx_u(&x, q[0]); tx_s(&x, " tipo="); tx_u(&x, q[2]);
        tx_s(&x, " giro="); tx_u(&x, q[6]); tx_s(&x, " uso="); tx_u(&x, q[8]); tx_s(&x, " fotograma="); tx_u(&x, frame);
        tx_s(&x, " prediccion_us="); if (pt >= t) tx_u(&x, pt - t); else { tx_c(&x, '-'); tx_u(&x, t - pt); }
        tx_ph(&x); tx_c(&x, '\n'); hs.emit_now(x.b, x.n);
    }
    return true;
}
static uint32_t et_dialogs(void);
static void et_summary(void)
{
    mw_s("    camara_retenida="); mw_u(cam_held); mw_s(" aperturas="); mw_u(cam_opens); mw_s(" configuraciones="); mw_u(cam_configs); mw_s(" inicios="); mw_u(cam_starts);
    mw_s(" imagenes="); mw_u(cam_frames); mw_s(" sin_imagen="); mw_u(cam_noimg); mw_s(" cierres="); mw_u(cam_closes); mw_s(" sin_cerrar="); mw_u((uint64_t)(cam_refs > 0 ? cam_refs : 0));
    mw_s(" memoria_gpu="); mw_s(cam_img ? "SI" : "NO"); mw_s(" seguimiento_retenido="); mw_u(cam_trk); mw_c('\n');
    mw_s("    cabeza="); mw_u(head_n); mw_s(" sensores="); mw_u(head_sensor); mw_s(" fotogramas="); mw_u(vr_starts + vr_starts2d);
    mw_s(" de_tamano_real="); mw_u(vr_real_n); mw_s(" muestras="); mw_u(vr_samples); mw_s(" ventanas="); mw_u(et_dialogs());
    mw_s(" contenido_en_etapa="); mw_s(vr_ok_at ? vr_ok_etapa : "-"); mw_c('\n');
}
