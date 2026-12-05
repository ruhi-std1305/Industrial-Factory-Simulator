#if defined(__APPLE__)
#  include <GLUT/glut.h>
#elif defined(__has_include)
#  if __has_include(<GL/freeglut.h>)
#    include <GL/freeglut.h>
#  else
#    include <GL/glut.h>
#  endif
#else
#  include <GL/glut.h>
#endif
#ifdef _WIN32
#  include <mmsystem.h>   // waveOut types for sound (winmm.dll is loaded at run time)
#endif
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdarg>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>
#include <deque>
#include <algorithm>
using namespace std;

// ------------------------------ constants ----------------------------
static const int   WIN_W = 1280, WIN_H = 720, FACT_W = 980;
static const float PI = 3.14159265358979f;
static const float FLOOR_Y = 90.f, BELT_TOP = 400.f, PROD_SIZE = 36.f, PROD_Y = 418.f;
static const float C1_X0 = 90.f, C1_X1 = 390.f, C2_X0 = 510.f, C2_X1 = 950.f;   // conveyor 2 now reaches the Type A gate
static const float PICK_X = 355.f, PLACE_X = 545.f, SCAN_X = 620.f;
static const float BIN_CX[4] = {600.f, 760.f, 840.f, 920.f};    // 0 reject, 1 type C, 2 type B, 3 type A
static const float GATE_X[4] = {690.f, 760.f, 840.f, 920.f};    // trapdoor positions on conveyor 2
static const float C3_X0 = 570.f, C3_X1 = 720.f, C3_TOP = 230.f; // 3rd (reject) conveyor
static const float SX = 450.f, SY = 440.f, L1 = 100.f, L2 = 100.f;  // robot shoulder
static const float WARN_T = 70.f, STOP_T = 85.f, REC_T = 50.f;
static const float DOCK_X = 800.f, WH_X = 372.f, CHG_X = 165.f;
static const float FIRE_X[3] = {240.f, 450.f, 700.f}, FIRE_Y[3] = {376.f, 440.f, 376.f};
static const float ZX0 = 390.f, ZX1 = 520.f, ZY0 = 4.f, ZY1 = 88.f;  // restricted zone

// ------------------------------ data types ---------------------------
enum PState { P_DROP, P_C1, P_WAIT, P_GRIP, P_C2, P_C3, P_FALL, P_DONE };
struct Product { float x, y, vy; int type; bool defect, scanned; PState st; int dest; float wt; int stage; bool jam; };
struct Machine { const char* name; float temp, runtime; int st; float heatBase, powerBase; bool maint; float load, power; float heatAvg, eta; bool predAlert; };
struct LogE { string s; int lvl; float t; };
struct Part { float x, y, z, vx, vy, life, maxlife, sz; int kind; };   // kind 0 smoke, 1 spark, 2 steam, 3 water, 4 flame, 5 fire smoke
enum { F_IDLE, F_TO_DOCK, F_LOAD, F_TO_WH, F_UNLOAD, F_TO_CHG, F_CHARGE };
enum { S_CLANK, S_BEEP, S_BUZZ, S_THUD, S_HORN, S_CRASH };

// ------------------------------ globals ------------------------------
static int winW = WIN_W, winH = WIN_H;
static float vpX = 0, vpY = 0, vpS = 1;
static bool simRun = true, estop = false, safetyPause = false, proximity = false, nightMode = false, fkYield = false;
static float speedF = 1.f, simTime = 0.f, safeSince = 0.f;
static int nProduced = 0, nScanned = 0, nAccepted = 0, nRejected = 0, nDelivered = 0, nCollisions = 0;
static int binCnt[4] = {0, 0, 0, 0}, nType[3] = {0, 0, 0};
static float spawnT = 0, beltOff1 = 0, beltOff2 = 0, rollerAng = 0, scanFlash = 0, colCool = 0, collisionFlash = 0;
static bool scanBad = false, nextDefect = false, feederBlocked = false, jamAlert = false, soundOn = true;
static float gateOpen[4] = {0, 0, 0, 0}, scanWt = 0, jamSince = 0;
// AI worker (walks on its own)
static float aiX = 760, aiY = 65, aiTX = 760, aiTY = 65, aiWait = 1, aiPhase = 0; static int aiFace = -1; static bool aiMoving = false;
// section 3: safety & automation
static bool curtainTrip = false, workerInside = false, prevInside = false, fireAlarm = false, sprinklers = false, fireOut = false, fkDead = false;
static int fireM = -1, fireNext = 0;
static float fireInt = 0, smokeDen = 0, sprinkT = 0, sprinkX = 450, fkBat = 100.f, fkSwapT = 0, peakPower = 0, fireAcc = 0, waterAcc = 0;
static int nCurtain = 0, nFire = 0, nJams = 0, nEstops = 0, nOverheat = 0, nCharges = 0, nInfoL = 0, nWarnL = 0, nAlarmL = 0;
static FILE* logF = NULL;
// section 4: analytics + demo scenarios
static int dashTab = 0;
static float tTotal = 0, tRun = 0, idealUnits = 0, bucketT = 0, scenClock = 0;
static int lastAcc = 0, lastRej = 0, scenId = -1, scenStep = 0;
static deque<pair<int, int> > chartB;
static bool wAuto = false, svNight = false, sv3d = false; static float wTX = 0, wTY = 0, svSpeed = 1, svCX = 490, svCY = 360, svCZ = 1;
static string scenText;
static void setCam(float x, float y, float z);
static Machine M[4];
static vector<Product> prods;
static deque<LogE> logs;
static deque<float> scanTimes, powerHist;
static vector<Part> parts;
static float emitAcc[4] = {0, 0, 0, 0};
static float totalPower = 0, histT = 0, faultTimer = 0; static int faultM = 0, faultNext = 1;
static bool keyState[256]; static bool arrowK[4];
// worker
static float wx = 235, wy = 68, wPhase = 0; static int wFace = 1; static bool wMoving = false;
// robot arm (joint space)
static float WA1[7], WA2[7], H1, H2, ar1, ar2;
static int armStep = -1; static float armT = 0, armDur = 1, armF1, armF2, armPause = 0, grip = 0;
static bool armArrived = false, gripTgt = false;
// forklift
static float fx = WH_X, fTimer = 0, forkH = 0, forkTgt = 0, fWheel = 0, rackClear = 0;
static int fdir = -1, fst = F_IDLE; static bool fLoaded = false, fUnloaded = false;
static vector<int> cargo, rackItems;
// camera
static float camX = 490, camY = 360, camZ = 1, camTX = 490, camTY = 360, camTZ = 1;
static bool mode3d = false, wantShot = false, dragging = false;
static float yaw = -25.f, pitch = 14.f;
static int dragBtn = 0, lastMX = 0, lastMY = 0, shotNo = 0;
static GLuint texConcrete = 0, texPlaster = 0, texBrick = 0, texCard = 0, texMetal = 0;
// pushes a depth layer in 3D mode (does nothing in 2D mode)
struct ZL { ZL(float z) { if (mode3d) { glPushMatrix(); glTranslatef(0, 0, z); } } ~ZL() { if (mode3d) glPopMatrix(); } };

// ------------------------------ draw helpers -------------------------
static void C(float r, float g, float b, float a = 1.f) { glColor4f(r, g, b, a); }
static void rect(float x, float y, float w, float h) {
    glBegin(GL_QUADS); glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x + w, y + h); glVertex2f(x, y + h); glEnd();
}
static void gradV(float x, float y, float w, float h, float r1, float g1, float b1, float r2, float g2, float b2, float a = 1.f) {
    glBegin(GL_QUADS); glColor4f(r1, g1, b1, a); glVertex2f(x, y); glVertex2f(x + w, y);
    glColor4f(r2, g2, b2, a); glVertex2f(x + w, y + h); glVertex2f(x, y + h); glEnd();
}
static void gradH(float x, float y, float w, float h, float r1, float g1, float b1, float r2, float g2, float b2, float a = 1.f) {
    glBegin(GL_QUADS); glColor4f(r1, g1, b1, a); glVertex2f(x, y); glVertex2f(x, y + h);
    glColor4f(r2, g2, b2, a); glVertex2f(x + w, y + h); glVertex2f(x + w, y); glEnd();
}
static void circle(float cx, float cy, float r, int n = 28) {
    glBegin(GL_TRIANGLE_FAN); glVertex2f(cx, cy);
    for (int i = 0; i <= n; i++) { float a = 2 * PI * i / n; glVertex2f(cx + r * cosf(a), cy + r * sinf(a)); }
    glEnd();
}
static void ring(float cx, float cy, float r0, float r1, float a0 = 0, float a1 = 2 * PI, int n = 40) {
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= n; i++) { float a = a0 + (a1 - a0) * i / n;
        glVertex2f(cx + r0 * cosf(a), cy + r0 * sinf(a)); glVertex2f(cx + r1 * cosf(a), cy + r1 * sinf(a)); }
    glEnd();
}
static void thick(float x1, float y1, float x2, float y2, float w) {
    float dx = x2 - x1, dy = y2 - y1, l = sqrtf(dx * dx + dy * dy); if (l < 1e-4f) return;
    float nx = -dy / l * w / 2, ny = dx / l * w / 2;
    glBegin(GL_QUADS); glVertex2f(x1 + nx, y1 + ny); glVertex2f(x2 + nx, y2 + ny); glVertex2f(x2 - nx, y2 - ny); glVertex2f(x1 - nx, y1 - ny); glEnd();
}
static void tri(float x1, float y1, float x2, float y2, float x3, float y3) {
    glBegin(GL_TRIANGLES); glVertex2f(x1, y1); glVertex2f(x2, y2); glVertex2f(x3, y3); glEnd();
}
static string fmt(const char* f, ...) {
    char b[160]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); return string(b);
}
static void text(float x, float y, const string& s, void* f = GLUT_BITMAP_HELVETICA_12) {
    glRasterPos2f(x, y); for (char ch : s) glutBitmapCharacter(f, ch);
}
static float tw(const string& s, void* f = GLUT_BITMAP_HELVETICA_12) { return (float)glutBitmapLength(f, (const unsigned char*)s.c_str()); }
static void textC(float cx, float y, const string& s, void* f = GLUT_BITMAP_HELVETICA_12) { text(cx - tw(s, f) / 2, y, s, f); }
static void textR(float rx, float y, const string& s, void* f = GLUT_BITMAP_HELVETICA_12) { text(rx - tw(s, f), y, s, f); }
static bool blinkOn(float hz) { return fmodf(simTime * hz, 1.0f) < 0.5f; }
static float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static void addBlend() { glBlendFunc(GL_SRC_ALPHA, GL_ONE); }
static void normBlend() { glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); }
static void glowLED(float x, float y, float r, float R, float G, float B, bool on) {
    if (on) { addBlend(); C(R, G, B, .22f); circle(x, y, r * 3.2f); C(R, G, B, .35f); circle(x, y, r * 1.8f); normBlend(); C(R, G, B); }
    else C(R * .25f, G * .25f, B * .25f);
    circle(x, y, r); C(1, 1, 1, on ? .6f : .15f); circle(x - r * .3f, y + r * .3f, r * .35f);
}

// ------------------------------ textures / 3D / shadows --------------
static float hashN(int x, int y, int s) {
    unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u + (unsigned)s * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; return (h & 0xffff) / 65535.f;
}
static float vnoise(float x, float y, int px, int py, int s) {   // tileable value noise
    int xi = (int)floorf(x), yi = (int)floorf(y); float ux = x - xi, uy = y - yi;
    ux = ux * ux * (3 - 2 * ux); uy = uy * uy * (3 - 2 * uy);
    int x0 = ((xi % px) + px) % px, x1 = (x0 + 1) % px, y0 = ((yi % py) + py) % py, y1 = (y0 + 1) % py;
    float a = hashN(x0, y0, s), b = hashN(x1, y0, s), c = hashN(x0, y1, s), d = hashN(x1, y1, s);
    return (a + (b - a) * ux) * (1 - uy) + (c + (d - c) * ux) * uy;
}
// kind: 0 concrete, 1 plaster, 2 brick, 3 cardboard, 4 brushed metal
static GLuint makeTex(int kind) {
    const int N = 128; static unsigned char buf[N * N * 4];
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
        float u = x / (float)N, v = y / (float)N; float val = .5f, str = 0.f;
        unsigned char R = 255, G = 255, B = 255, A = 0;
        if (kind == 0) { val = .5f * vnoise(u * 8, v * 8, 8, 8, 1) + .3f * vnoise(u * 16, v * 16, 16, 16, 2) + .2f * vnoise(u * 32, v * 32, 32, 32, 3); if (hashN(x, y, 9) > .99f) val = .3f; str = .4f; }
        else if (kind == 1) { val = .6f * vnoise(u * 4, v * 4, 4, 4, 4) + .4f * vnoise(u * 16, v * 16, 16, 16, 5); str = .22f; }
        else if (kind == 3) { val = .6f * vnoise(u * 64, v * 4, 64, 4, 6) + .4f * vnoise(u * 32, v * 16, 32, 16, 7); str = .8f; }
        else if (kind == 4) { val = .7f * vnoise(u * 4, v * 64, 4, 64, 8) + .3f * vnoise(u * 8, v * 32, 8, 32, 9); str = .7f; }
        if (kind != 2) {
            float d = (val - .5f) * 3.2f * str;
            if (d > 0) { R = G = B = 255; A = (unsigned char)(clampf(d, 0, 1) * 255); }
            else { R = G = B = 0; A = (unsigned char)(clampf(-d, 0, 1) * 255); }
        } else {
            float rv = v * 4.f; int row = (int)rv; float fv = rv - row;
            float bu = u * 2.f + (row % 2) * .5f; int bid = (int)floorf(bu); bu -= floorf(bu);
            if (fv < .1f || bu < .05f) { R = G = B = (unsigned char)(185 + 25 * hashN(x, y, 13)); A = 215; }
            else { float hv = hashN(bid, row, 11), nz = hashN(x, y, 12) - .5f;
                R = (unsigned char)clampf(120 + 80 * hv + 25 * nz, 0, 255); G = (unsigned char)clampf(55 + 30 * hv + 12 * nz, 0, 255); B = (unsigned char)clampf(40 + 20 * hv + 10 * nz, 0, 255); A = 225; }
        }
        unsigned char* q = &buf[(y * N + x) * 4]; q[0] = R; q[1] = G; q[2] = B; q[3] = A;
    }
    GLuint t; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, N, N, 0, GL_RGBA, GL_UNSIGNED_BYTE, buf);
    return t;
}
static void initTextures() { texConcrete = makeTex(0); texPlaster = makeTex(1); texBrick = makeTex(2); texCard = makeTex(3); texMetal = makeTex(4); }
static void texRect(GLuint t, float x, float y, float w, float h, float tx, float ty, float a = 1.f) {
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, t); C(1, 1, 1, a);
    glBegin(GL_QUADS); glTexCoord2f(0, 0); glVertex2f(x, y); glTexCoord2f(tx, 0); glVertex2f(x + w, y);
    glTexCoord2f(tx, ty); glVertex2f(x + w, y + h); glTexCoord2f(0, ty); glVertex2f(x, y + h); glEnd();
    glDisable(GL_TEXTURE_2D);
}
// top + side faces of a box (only in 3D mode). zf = front plane, zb = back plane
static void slab(float x, float y, float w, float h, float zf, float zb, float r, float g, float b) {
    if (!mode3d) return;
    glBegin(GL_QUADS);
    C(r * .45f, g * .45f, b * .45f); glVertex3f(x, y, zb); glVertex3f(x + w, y, zb); glVertex3f(x + w, y + h, zb); glVertex3f(x, y + h, zb);
    C(r * .6f, g * .6f, b * .6f); glVertex3f(x, y, zf); glVertex3f(x, y + h, zf); glVertex3f(x, y + h, zb); glVertex3f(x, y, zb);
    C(r * .72f, g * .72f, b * .72f); glVertex3f(x + w, y, zf); glVertex3f(x + w, y + h, zf); glVertex3f(x + w, y + h, zb); glVertex3f(x + w, y, zb);
    C(r, g, b); glVertex3f(x, y + h, zf); glVertex3f(x + w, y + h, zf); glVertex3f(x + w, y + h, zb); glVertex3f(x, y + h, zb);
    glEnd();
}
// soft horizontal shadow (ellipse on a floor / belt surface)
static void hShadow(float x, float y, float z, float rx, float rz, float a) {
    glBegin(GL_TRIANGLE_FAN); C(0, 0, 0, a);
    if (mode3d) { glVertex3f(x, y + .5f, z); C(0, 0, 0, 0); for (int i = 0; i <= 24; i++) { float t = 2 * PI * i / 24; glVertex3f(x + rx * cosf(t), y + .5f, z + rz * sinf(t)); } }
    else { float ry = max(2.f, rz * .16f); glVertex2f(x, y); C(0, 0, 0, 0); for (int i = 0; i <= 24; i++) { float t = 2 * PI * i / 24; glVertex2f(x + rx * cosf(t), y + ry * sinf(t)); } }
    glEnd();
}

// ------------------------------ log ----------------------------------
static void logFileOpen() {
    logF = fopen("factory_log.txt", "a"); if (!logF) return;
    time_t t = time(NULL); char tb[64]; strftime(tb, sizeof tb, "%Y-%m-%d %H:%M:%S", localtime(&t));
    fprintf(logF, "\n===== SESSION START %s =====\n", tb); fflush(logF);
}
static void addLog(const string& s, int lvl = 0) {
    logs.push_front({s, lvl, simTime}); if (logs.size() > 6) logs.pop_back();
    if (lvl == 2) nAlarmL++; else if (lvl == 1) nWarnL++; else nInfoL++;
    if (logF) {
        time_t t = time(NULL); char tb[16]; strftime(tb, sizeof tb, "%H:%M:%S", localtime(&t)); int sm = (int)simTime;
        fprintf(logF, "[%s | T+%02d:%02d] %-5s %s\n", tb, sm / 60, sm % 60, lvl == 2 ? "ALARM" : (lvl == 1 ? "WARN" : "INFO"), s.c_str()); fflush(logF);
    }
}
static void sfx(int type);
static float fkBaseY() { return mode3d ? FLOOR_Y + 1.f : 18.f; }
static void burst(float x, float y, float z, int n) {      // shower of sparks
    for (int i = 0; i < n; i++) {
        Part p; float a = (rand() % 628) / 100.f, sp = 80.f + rand() % 180;
        p.x = x; p.y = y; p.z = z; p.vx = cosf(a) * sp; p.vy = fabsf(sinf(a)) * sp + 60.f;
        p.maxlife = p.life = .4f + (rand() % 50) / 100.f; p.sz = 2.5f; p.kind = 1; parts.push_back(p);
    }
}

// ------------------------------ state helpers ------------------------
static bool active(int i) { return simRun && !estop && !fireAlarm && M[i].st != 2 && (i == 3 || !safetyPause); }
// the forklift only counts as "moving" while it really is (not while its battery is being swapped)
static bool fkMoving() { return !fkDead && (fst == F_TO_DOCK || fst == F_TO_WH || fst == F_TO_CHG || fst == F_LOAD || fst == F_UNLOAD); }
static bool anyStop() { for (int i = 0; i < 4; i++) if (M[i].st == 2) return true; return false; }
static bool anyWarn() { for (int i = 0; i < 4; i++) if (M[i].st == 1) return true; return false; }

static void resetMachines() {
    const char* n[4] = {"Conveyor 1", "Robot Arm", "Conveyor 2", "Forklift"};
    float h[4] = {1.1f, 1.5f, 1.1f, 1.0f}, p[4] = {2.5f, 5.0f, 2.5f, 3.5f};
    for (int i = 0; i < 4; i++) M[i] = {n[i], 28.f, 0.f, 0, h[i], p[i], false, 0.f, 0.f, 0.f, -1.f, false};
}

// ------------------------------ robot kinematics ---------------------
static void fk(float a1, float a2, float& ex, float& ey, float& elx, float& ely) {
    elx = SX + L1 * cosf(a1); ely = SY + L1 * sinf(a1); ex = elx + L2 * cosf(a2); ey = ely + L2 * sinf(a2);
}
static void solveIK(float tx, float ty, int sgn, float& a1, float& a2) {
    float dx = tx - SX, dy = ty - SY, d = sqrtf(dx * dx + dy * dy);
    float c = clampf((L1 * L1 + d * d - L2 * L2) / (2 * L1 * d), -1.f, 1.f);
    a1 = atan2f(dy, dx) + sgn * acosf(c);
    float elx = SX + L1 * cosf(a1), ely = SY + L1 * sinf(a1);
    a2 = atan2f(ty - ely, tx - elx);
    while (a2 < -PI / 2) a2 += 2 * PI;
    while (a2 >= 1.5f * PI) a2 -= 2 * PI;
}
static void initArm() {
    const float tx[7] = {355, 355, 355, 545, 545, 545, 450}, ty[7] = {540, 460, 540, 540, 460, 540, 590};
    const int sg[7] = {-1, -1, -1, 1, 1, 1, -1};
    solveIK(450, 590, -1, H1, H2);
    for (int i = 0; i < 7; i++) solveIK(tx[i], ty[i], sg[i], WA1[i], WA2[i]);
    ar1 = H1; ar2 = H2; armStep = -1; armPause = 0; armArrived = false; grip = 0; gripTgt = false;
}

