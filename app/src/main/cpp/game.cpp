#include <jni.h>
#include <GLES2/gl2.h>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <vector>
using namespace std;

static const float WS = 3200, PI_ = 3.14159265f;
struct Bld { float x, y, w, h, z, r, g, b; };
struct Car { float x, y, a, sp, r, g, b; bool pl; };
struct Ped { float x, y, a; bool alive; float r, g, b; };
struct Bul { float x, y, vx, vy; int l; };
static vector<Bld> B; static vector<Car> C; static vector<Ped> N; static vector<Bul> U;
static float px = 200, py = 150, pa = 0, jx, jy, camx = 200, camy = 150;
static int fireF, hp = 100, cash = 0, inCar = -1, cd = 0, sw = 1, sh = 1;
static GLuint prog; static GLint lC, lS, lA, lCam, lView, lCol, lCirc;

static float rnd() { return rand() / (float)RAND_MAX; }
static float rd(int k) { return 200.f + 400.f * k; }
static float wrapA(float a) { while (a > PI_) a -= 2 * PI_; while (a < -PI_) a += 2 * PI_; return a; }
static bool hit(float x, float y, float r) {
    for (auto& b : B) {
        float tx = fmaxf(b.x, fminf(x, b.x + b.w)), ty = fmaxf(b.y, fminf(y, b.y + b.h));
        if ((x - tx) * (x - tx) + (y - ty) * (y - ty) < r * r) return true;
    }
    return x < 40 || y < 40 || x > WS - 40 || y > WS - 40;
}
static GLuint mk(GLenum t, const char* s) { GLuint h = glCreateShader(t); glShaderSource(h, 1, &s, 0); glCompileShader(h); return h; }

static const char* VS =
 "attribute vec2 p;uniform vec2 uC,uS,uCam,uView;uniform float uA;varying vec2 v;"
 "void main(){v=p;float c=cos(uA),s=sin(uA);vec2 q=p*uS;q=vec2(q.x*c-q.y*s,q.x*s+q.y*c)+uC;"
 "gl_Position=vec4((q.x-uCam.x)/uView.x,-(q.y-uCam.y)/uView.y,0.,1.);}";
static const char* FS =
 "precision mediump float;uniform vec4 uCol;uniform float uCirc;varying vec2 v;"
 "void main(){if(uCirc>.5&&length(v)>1.)discard;gl_FragColor=uCol;}";

static void dr(float x, float y, float hw, float hh, float a, float r, float g, float b, float al = 1, int circ = 0) {
    glUniform2f(lC, x, y); glUniform2f(lS, hw, hh); glUniform1f(lA, a);
    glUniform4f(lCol, r, g, b, al); glUniform1f(lCirc, (float)circ);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

static void update() {
    if (inCar >= 0) {
        Car& c = C[inCar];
        float m = hypotf(jx, jy);
        if (m > .2f) { c.a += wrapA(atan2f(jy, jx) - c.a) * .07f; c.sp = fminf(9, c.sp + .25f); }
        else c.sp *= .95f;
        float nx = c.x + cosf(c.a) * c.sp, ny = c.y + sinf(c.a) * c.sp;
        if (hit(nx, ny, 18)) c.sp *= -.3f; else { c.x = nx; c.y = ny; }
        px = c.x; py = c.y; pa = c.a;
    } else if (hypotf(jx, jy) > .1f) {
        pa = atan2f(jy, jx);
        float nx = px + jx * 3.6f, ny = py + jy * 3.6f;
        if (!hit(nx, py, 12)) px = nx;
        if (!hit(px, ny, 12)) py = ny;
    }
    for (auto& c : C) if (!c.pl) {
        float nx = c.x + cosf(c.a) * c.sp, ny = c.y + sinf(c.a) * c.sp;
        if (hit(nx, ny, 18)) c.a += PI_; else { c.x = nx; c.y = ny; }
    }
    if (cd > 0) cd--;
    if (fireF && inCar < 0 && cd == 0) {
        cd = 14; float best = 500, ang = pa;
        for (auto& n : N) if (n.alive) {
            float d = hypotf(n.x - px, n.y - py), a = atan2f(n.y - py, n.x - px);
            if (d < best && fabsf(wrapA(a - pa)) < 1.2f) { best = d; ang = a; }
        }
        pa = ang; U.push_back({px + cosf(ang) * 20, py + sinf(ang) * 20, cosf(ang) * 17, sinf(ang) * 17, 50});
    }
    for (int i = (int)U.size() - 1; i >= 0; i--) {
        Bul& b = U[i]; b.x += b.vx; b.y += b.vy; bool rm = --b.l <= 0 || hit(b.x, b.y, 1);
        for (auto& n : N) if (n.alive && hypotf(b.x - n.x, b.y - n.y) < 14) { n.alive = false; cash += 25; rm = true; break; }
        if (rm) U.erase(U.begin() + i);
    }
    for (auto& n : N) if (n.alive) {
        if (rnd() < .02f) n.a += (rnd() - .5f) * 2;
        float nx = n.x + cosf(n.a), ny = n.y + sinf(n.a);
        if (hit(nx, ny, 9)) n.a += PI_; else { n.x = nx; n.y = ny; }
        for (auto& c : C) if (fabsf(c.sp) > 2.2f && hypotf(c.x - n.x, c.y - n.y) < 24) { n.alive = false; cash += 25; }
    }
    camx += (px - camx) * .1f; camy += (py - camy) * .1f;
}

static void render() {
    glClearColor(.05f, .06f, .09f, 1); glClear(GL_COLOR_BUFFER_BIT);
    float zoom = sh / 700.f, vw = sw / 2.f / zoom, vh = 350.f;
    glUseProgram(prog);
    glUniform2f(lCam, camx, camy); glUniform2f(lView, vw, vh);
    dr(WS / 2, WS / 2, WS / 2, WS / 2, 0, .29f, .31f, .38f);
    for (int k = 0; k < 8; k++) {
        dr(rd(k), WS / 2, 65, WS / 2, 0, .12f, .13f, .16f);
        dr(WS / 2, rd(k), WS / 2, 65, 0, .12f, .13f, .16f);
    }
    for (auto& n : N) if (n.alive) dr(n.x, n.y, 8, 8, 0, n.r, n.g, n.b, 1, 1);
    for (auto& c : C) {
        dr(c.x + 3, c.y + 5, 23, 12, c.a, 0, 0, 0, .35f);
        dr(c.x, c.y, 23, 12, c.a, c.r, c.g, c.b);
        dr(c.x + cosf(c.a) * 3, c.y + sinf(c.a) * 3, 9, 8, c.a, .03f, .05f, .1f);
    }
    if (inCar < 0) { dr(px, py, 11, 11, 0, .1f, .75f, .35f, 1, 1); dr(px + cosf(pa) * 14, py + sinf(pa) * 14, 9, 3, pa, .6f, .65f, .7f); }
    for (auto& b : U) dr(b.x, b.y, 4, 4, 0, 1, .85f, .3f, 1, 1);
    for (auto& b : B) {
        float cx = b.x + b.w / 2, cy = b.y + b.h / 2;
        dr(cx + b.z * .2f, cy + b.z * .3f, b.w / 2, b.h / 2, 0, 0, 0, 0, .3f);
        for (int s = 0; s <= 5; s++) {
            float t = s / 5.f, k = b.z * .0011f * t, sh2 = .45f + .55f * t;
            dr(cx + (cx - camx) * k, cy + (cy - camy) * k, b.w / 2, b.h / 2, 0, b.r * sh2, b.g * sh2, b.b * sh2);
        }
    }
}

extern "C" {
JNIEXPORT void JNICALL Java_com_blockcity_game_Native_init(JNIEnv*, jclass) {
    srand((unsigned)time(0));
    B.clear(); C.clear(); N.clear(); U.clear(); inCar = -1; hp = 100; cash = 0; px = 200; py = 150;
    for (int i = 0; i < 7; i++) for (int j = 0; j < 7; j++) if (rnd() < .8f) {
        float s = 234, w = s - rnd() * 40, h = s - rnd() * 40, g = .28f + rnd() * .12f;
        B.push_back({rd(i) + 83, rd(j) + 83, w, h, 70 + rnd() * 240, g * .8f, g, g * 1.25f});
    }
    for (int i = 0; i < 16; i++)
        C.push_back({rd(rand() % 8) + 24, 100 + rnd() * 3000, PI_ / 2, 3, rnd(), rnd(), rnd(), false});
    for (int i = 0; i < 40; i++) {
        float x, y; do { x = 100 + rnd() * 3000; y = 100 + rnd() * 3000; } while (hit(x, y, 10));
        N.push_back({x, y, rnd() * 6.28f, true, .5f + rnd() * .5f, .3f + rnd() * .5f, .5f + rnd() * .5f});
    }
    GLuint vs = mk(GL_VERTEX_SHADER, VS), fs = mk(GL_FRAGMENT_SHADER, FS);
    prog = glCreateProgram(); glAttachShader(prog, vs); glAttachShader(prog, fs);
    glBindAttribLocation(prog, 0, "p"); glLinkProgram(prog); glUseProgram(prog);
    lC = glGetUniformLocation(prog, "uC"); lS = glGetUniformLocation(prog, "uS"); lA = glGetUniformLocation(prog, "uA");
    lCam = glGetUniformLocation(prog, "uCam"); lView = glGetUniformLocation(prog, "uView");
    lCol = glGetUniformLocation(prog, "uCol"); lCirc = glGetUniformLocation(prog, "uCirc");
    static const float quad[] = {-1, -1, 1, -1, -1, 1, 1, 1};
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, quad);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}
JNIEXPORT void JNICALL Java_com_blockcity_game_Native_resize(JNIEnv*, jclass, jint w, jint h) { sw = w; sh = h; glViewport(0, 0, w, h); }
JNIEXPORT void JNICALL Java_com_blockcity_game_Native_frame(JNIEnv*, jclass) { update(); render(); }
JNIEXPORT void JNICALL Java_com_blockcity_game_Native_input(JNIEnv*, jclass, jfloat x, jfloat y, jint f) { jx = x; jy = y; fireF = f; }
JNIEXPORT void JNICALL Java_com_blockcity_game_Native_enter(JNIEnv*, jclass) {
    if (inCar >= 0) { Car& c = C[inCar]; c.pl = false; c.sp = 0; px = c.x + 36; py = c.y; inCar = -1; return; }
    int b = -1; float bd = 75;
    for (int i = 0; i < (int)C.size(); i++) { float d = hypotf(C[i].x - px, C[i].y - py); if (d < bd) { bd = d; b = i; } }
    if (b >= 0) { inCar = b; C[b].pl = true; C[b].sp = 0; }
}
JNIEXPORT jint JNICALL Java_com_blockcity_game_Native_hp(JNIEnv*, jclass) { return hp; }
JNIEXPORT jint JNICALL Java_com_blockcity_game_Native_cash(JNIEnv*, jclass) { return cash; }
}