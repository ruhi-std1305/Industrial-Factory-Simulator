// =====================================================================
//                              DRAWING
// =====================================================================
static void drawDrum(float cx, float cy, float s) {
    float x = cx - s / 2, y = cy - s / 2, r = s / 2;
    if (mode3d) {
        const int N = 20;
        for (int band = 0; band < 3; band++) {
            float y0 = y, y1 = y + s, rr = r, br = 1.f;
            if (band == 1) { y0 = y + s * .18f; y1 = y + s * .26f; rr = r + .6f; br = .55f; }
            if (band == 2) { y0 = y + s * .74f; y1 = y + s * .82f; rr = r + .6f; br = .55f; }
            glBegin(GL_QUAD_STRIP);
            for (int k = 0; k <= N; k++) {
                float t = 2 * PI * k / N, sh = (.55f + .45f * cosf(t - 2.2f)) * br;
                C(.2f * sh, .75f * sh, .35f * sh);
                glVertex3f(cx + rr * cosf(t), y0, rr * sinf(t)); glVertex3f(cx + rr * cosf(t), y1, rr * sinf(t));
            }
            glEnd();
        }
        C(.35f, .8f, .45f); glBegin(GL_TRIANGLE_FAN); glVertex3f(cx, y + s, 0);
        for (int k = 0; k <= N; k++) { float t = 2 * PI * k / N; glVertex3f(cx + r * cosf(t), y + s, r * sinf(t)); }
        glEnd();
        return;
    }
    gradH(x, y, s / 2, s, .08f, .36f, .15f, .3f, .78f, .42f); gradH(x + s / 2, y, s / 2, s, .3f, .78f, .42f, .06f, .3f, .12f);
    C(.04f, .2f, .08f, .8f); rect(x, y + s * .18f, s, s * .08f); rect(x, y + s * .74f, s, s * .08f);
    glPushMatrix(); glTranslatef(cx, y + s, 0); glScalef(1.f, .22f, 1.f); C(.4f, .88f, .5f); circle(0, 0, r); glPopMatrix();
    C(1, 1, 1, .85f); rect(cx - 7, cy - 5, 14, 9);
    C(0, 0, 0, .5f); glLineWidth(1.3f); glBegin(GL_LINES); glVertex2f(x, y); glVertex2f(x, y + s); glVertex2f(x + s, y); glVertex2f(x + s, y + s); glEnd();
}
static void drawProductBox(float cx, float cy, float s, int type, bool gray = false) {
    if (type == 2 && !gray) { drawDrum(cx, cy, s); return; }
    float x = cx - s / 2, y = cy - s / 2;
    if (mode3d) {
        float cr = gray ? .6f : (type == 0 ? .3f : .98f), cg = gray ? .6f : (type == 0 ? .58f : .7f), cb = gray ? .62f : (type == 0 ? .95f : .3f);
        glPushMatrix(); glTranslatef(0, 0, s * .5f); slab(x, y, s, s, 0, -s, cr, cg, cb);
    }
    if (gray) gradV(x, y, s, s, .35f, .35f, .37f, .6f, .6f, .62f);
    else if (type == 0) gradV(x, y, s, s, .1f, .3f, .68f, .3f, .58f, .96f);
    else gradV(x, y, s, s, .78f, .4f, .08f, .98f, .7f, .3f);
    texRect(texCard, x, y, s, s, 1.f, 1.f, .6f);
    C(1, 1, 1, .28f); rect(x, y + s - 4, s, 4);
    C(0, 0, 0, .3f); rect(x, y, s, 3);
    if (type == 0 || gray) { C(.95f, .95f, .9f, .8f); rect(cx - 3, y, 6, s); }
    else { C(.45f, .22f, .05f, .55f); rect(x, cy - 2, s, 4); rect(cx - 2, y, 4, s); C(1, 1, 1, .85f); rect(x + 4, y + 4, s * .28f, s * .22f); }
    C(0, 0, 0, .55f); glLineWidth(1.3f);
    glBegin(GL_LINE_LOOP); glVertex2f(x, y); glVertex2f(x + s, y); glVertex2f(x + s, y + s); glVertex2f(x, y + s); glEnd();
    if (mode3d) glPopMatrix();
}

// fan whose vertices are clamped to the glass rectangle (so clouds / sun never leave the window)
static void skyBlob(float cx, float cy, float r, float x0, float y0, float x1, float y1, int n = 16) {
    glBegin(GL_TRIANGLE_FAN); glVertex2f(clampf(cx, x0, x1), clampf(cy, y0, y1));
    for (int i = 0; i <= n; i++) { float a = 2 * PI * i / n; glVertex2f(clampf(cx + r * cosf(a), x0, x1), clampf(cy + r * sinf(a), y0, y1)); }
    glEnd();
}
static void skyCloud(float cx, float cy, float sc, float x0, float y0, float x1, float y1, float r, float g, float b, float a) {
    float fade = clampf(min(cx - x0, x1 - cx) / 28.f, 0.f, 1.f);      // fades in / out at the window edges
    C(r, g, b, a * fade);
    skyBlob(cx - 13 * sc, cy - 2 * sc, 9 * sc, x0, y0, x1, y1); skyBlob(cx, cy + 2 * sc, 12 * sc, x0, y0, x1, y1); skyBlob(cx + 14 * sc, cy - 2 * sc, 9 * sc, x0, y0, x1, y1);
    skyBlob(cx + 3 * sc, cy - 5 * sc, 8 * sc, x0, y0, x1, y1);
}
static void drawWindow(float x, float y, float w, float h, int idx) {
    C(.1f, .11f, .13f); rect(x - 6, y - 6, w + 12, h + 12);
    float span = w + 80.f;
    // two clouds per window drift slowly to the right and wrap around
    float c1x = x - 40.f + fmodf(idx * 37.f + simTime * (4.f + idx * .6f), span), c2x = x - 40.f + fmodf(idx * 61.f + 100.f + simTime * 2.5f, span);
    if (nightMode) {
        gradV(x, y, w, h, .05f, .07f, .18f, .01f, .02f, .07f);
        for (int i = 0; i < 7; i++) {      // twinkling stars
            float tws = clampf(.55f + .45f * sinf(simTime * (1.5f + (i % 3) * .7f) + i * 1.7f + idx), .1f, 1.f);
            C(1, 1, .9f, tws); rect(x + ((idx * 37 + i * 53) % 100) / 100.f * (w - 6) + 3, y + ((idx * 29 + i * 71) % 100) / 100.f * (h - 6) + 3, 2, 2);
        }
        if (idx == 1 || idx == 3) {        // moon drifting very slowly
            float mx = x + w * .7f + 10 * sinf(simTime * .08f + idx), my = y + h * .65f + 4 * sinf(simTime * .06f);
            C(.95f, .95f, .8f); circle(mx, my, 11); C(.04f, .06f, .16f); circle(mx + 5, my + 3, 10);
        }
        skyCloud(c1x, y + h * .68f, 1.f, x, y, x + w, y + h, .22f, .27f, .42f, .45f);
        skyCloud(c2x, y + h * .38f, .8f, x, y, x + w, y + h, .22f, .27f, .42f, .35f);
        float ph = fmodf(simTime + idx * 4.1f, 20.f);          // an occasional shooting star
        if (ph < 1.1f) { float t = ph / 1.1f; float sx = x + w * (.92f - .5f * t), sy = y + h * (.92f - .4f * t);
            C(1, 1, 1, 1.f - t); thick(sx, sy, sx + 14, sy + 6, 1.5f); }
    } else {
        gradV(x, y, w, h, .86f, .94f, 1, .42f, .7f, .98f);
        if (idx == 2) {                    // sun with a gently pulsing glow
            float sx = x + w * .7f + 8 * sinf(simTime * .15f), sy = y + h * .75f + 4 * sinf(simTime * .11f);
            addBlend(); C(1, .95f, .6f, .22f + .06f * sinf(simTime * 1.3f)); circle(sx, sy, 19.f); normBlend();
            C(1, .95f, .55f); circle(sx, sy, 12);
        }
        skyCloud(c1x, y + h * .66f, 1.f, x, y, x + w, y + h, 1, 1, 1, .88f);
        skyCloud(c2x, y + h * .36f, .75f, x, y, x + w, y + h, 1, 1, 1, .7f);
    }
    C(.1f, .11f, .13f); rect(x + w / 2 - 2, y, 4, h); rect(x, y + h / 2 - 2, w, 4);
    C(.72f, .74f, .78f); rect(x - 8, y - 10, w + 16, 5);
    if (!nightMode) {
        glBegin(GL_QUADS); C(1, .97f, .78f, .13f); glVertex2f(x, y); glVertex2f(x + w, y);
        C(1, .97f, .78f, 0); glVertex2f(x + w - 190, FLOOR_Y); glVertex2f(x - 190, FLOOR_Y); glEnd();
    }
}

static void drawBackground(bool wallP, bool floorP) {
    if (wallP) {
        if (mode3d) gradV(-400, FLOOR_Y, FACT_W + 800, 720 - FLOOR_Y, .40f, .45f, .5f, .68f, .72f, .76f);
        gradV(0, FLOOR_Y, FACT_W, 720 - FLOOR_Y, .40f, .45f, .5f, .68f, .72f, .76f);
        texRect(texPlaster, 0, FLOOR_Y, FACT_W, 630, 7, 4, .7f);
        C(0, 0, 0, .07f); for (float x = 0; x < FACT_W; x += 70) rect(x, FLOOR_Y, 2, 630);
        gradV(0, FLOOR_Y, FACT_W, 52, .22f, .25f, .29f, .32f, .35f, .4f);
        texRect(texBrick, 0, FLOOR_Y, FACT_W, 52, FACT_W / 128.f, 52 / 128.f, .65f);
        C(1, 1, 1, .15f); rect(0, FLOOR_Y + 50, FACT_W, 2);
        for (int i = 0; i < 5; i++) drawWindow(70 + i * 185.f, 610, 120, 85, i);
        C(.2f, .22f, .25f); rect(0, 698, FACT_W, 22);
        C(.3f, .32f, .36f); for (float x = 0; x < FACT_W; x += 120) { thick(x, 700, x + 60, 719, 3); thick(x + 60, 719, x + 120, 700, 3); }
        gradV(0, 573, FACT_W, 14, .1f, .28f, .38f, .38f, .68f, .78f);
        gradV(0, 553, FACT_W, 9, .55f, .08f, .06f, .95f, .3f, .22f);
        C(.15f, .17f, .2f); for (float x = 40; x < FACT_W; x += 150) { rect(x, 570, 6, 20); rect(x + 60, 550, 5, 15); }
        for (float x = 120; x < FACT_W; x += 150) { C(.75f, .77f, .8f); rect(x - 1.5f, 540, 3, 13); C(.9f, .15f, .1f); circle(x, 538, 3.f, 8); }   // sprinkler nozzles
    }
    if (floorP) {
        gradV(0, 0, FACT_W, FLOOR_Y, .29f, .3f, .32f, .52f, .53f, .55f);
        texRect(texConcrete, 0, 0, FACT_W, FLOOR_Y, FACT_W / 110.f, 1.f, .8f);
        C(0, 0, 0, .16f); glLineWidth(1.f);
        glBegin(GL_LINES);
        for (float x = -300; x < 1300; x += 110) { glVertex2f(490 + (x - 490) * 1.35f, 0); glVertex2f(x, FLOOR_Y); }
        glVertex2f(0, 28); glVertex2f(FACT_W, 28); glVertex2f(0, 62); glVertex2f(FACT_W, 62);
        glEnd();
        C(.97f, .82f, .1f, .9f); for (float x = 0; x < FACT_W; x += 44) rect(x, 47, 24, 3);
        C(.15f, .17f, .2f); rect(0, FLOOR_Y, FACT_W, 4);
        C(1, 1, 1, .35f); text(20, 16, "FORKLIFT LANE", GLUT_BITMAP_HELVETICA_10);
        C(.4f, 1, .5f, .45f); text(20, 64, "PEDESTRIAN WALKWAY", GLUT_BITMAP_HELVETICA_10);
    }
    if (wallP) {
        float lx[5] = {222, 407, 592, 777, 955};
        for (int i = 0; i < 5; i++) {
            C(.15f, .15f, .17f); rect(lx[i] - 1, 690, 2, 10);
            gradV(lx[i] - 22, 672, 44, 8, .75f, .75f, .72f, 1, 1, .9f); C(.25f, .27f, .3f); tri(lx[i] - 6, 690, lx[i] + 6, 690, lx[i] + 22, 680); tri(lx[i] - 6, 690, lx[i] - 22, 680, lx[i] + 22, 680);
        }
    }
}
// ---- 3D floor ----
static void fq(float x0, float z0, float x1, float z1) {
    glBegin(GL_QUADS); glVertex3f(x0, FLOOR_Y + .6f, z0); glVertex3f(x1, FLOOR_Y + .6f, z0); glVertex3f(x1, FLOOR_Y + .6f, z1); glVertex3f(x0, FLOOR_Y + .6f, z1); glEnd();
}
static void drawFloor3D() {
    glBegin(GL_QUADS); C(.3f, .31f, .33f); glVertex3f(-400, FLOOR_Y, -120); glVertex3f(FACT_W + 400, FLOOR_Y, -120);
    C(.52f, .53f, .55f); glVertex3f(FACT_W + 400, FLOOR_Y, 120); glVertex3f(-400, FLOOR_Y, 120); glEnd();
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, texConcrete); C(1, 1, 1, .85f);
    float a = -400 / 110.f, b = (FACT_W + 400) / 110.f, c = -120 / 110.f, d = 120 / 110.f;
    glBegin(GL_QUADS); glTexCoord2f(a, c); glVertex3f(-400, FLOOR_Y + .2f, -120); glTexCoord2f(b, c); glVertex3f(FACT_W + 400, FLOOR_Y + .2f, -120);
    glTexCoord2f(b, d); glVertex3f(FACT_W + 400, FLOOR_Y + .2f, 120); glTexCoord2f(a, d); glVertex3f(-400, FLOOR_Y + .2f, 120); glEnd();
    glDisable(GL_TEXTURE_2D);
    C(0, 0, 0, .18f); glLineWidth(1.f); glBegin(GL_LINES);
    for (float x = -440; x < FACT_W + 400; x += 110) { glVertex3f(x, FLOOR_Y + .4f, -120); glVertex3f(x, FLOOR_Y + .4f, 120); }
    for (float z = -110; z < 120; z += 110) { glVertex3f(-400, FLOOR_Y + .4f, z); glVertex3f(FACT_W + 400, FLOOR_Y + .4f, z); }
    glEnd();
    C(.97f, .82f, .1f, .9f); for (float x = 0; x < FACT_W; x += 44) fq(x, 50.5f, x + 24, 53.5f);
}
static void drawHazard3D() {
    float za = 100.f - ZY1, zb = 100.f - ZY0; bool pulse = safetyPause || proximity;
    C(1, .1f, .1f, pulse ? .25f + .2f * sinf(simTime * 8) : .1f); fq(ZX0, za, ZX1, zb);
    for (float x = ZX0; x < ZX1; x += 14) { bool yv = ((int)((x - ZX0) / 14)) % 2 == 0; float w = min(14.f, ZX1 - x);
        C(yv ? 1.f : .05f, yv ? .8f : .05f, yv ? 0.f : .05f, .95f); fq(x, za, x + w, za + 5); fq(x, zb - 5, x + w, zb); }
    for (float z = za; z < zb; z += 14) { bool yv = ((int)((z - za) / 14)) % 2 == 0; float d = min(14.f, zb - z);
        C(yv ? 1.f : .05f, yv ? .8f : .05f, yv ? 0.f : .05f, .95f); fq(ZX0, z, ZX0 + 5, z + d); fq(ZX1 - 5, z, ZX1, z + d); }
}

static void drawHazardZone() {
    if (mode3d) { drawHazard3D(); return; }
    bool pulse = safetyPause || proximity;
    C(1, .1f, .1f, pulse ? .25f + .2f * sinf(simTime * 8) : .1f); rect(ZX0, ZY0, ZX1 - ZX0, ZY1 - ZY0);
    for (float x = ZX0; x < ZX1; x += 14) {
        bool y = ((int)((x - ZX0) / 14)) % 2 == 0; float w = min(14.f, ZX1 - x);
        C(y ? 1.f : .05f, y ? .8f : .05f, y ? 0.f : .05f, .95f); rect(x, ZY0, w, 5); rect(x, ZY1 - 5, w, 5);
    }
    for (float yy = ZY0; yy < ZY1; yy += 14) {
        bool y = ((int)((yy - ZY0) / 14)) % 2 == 0; float h = min(14.f, ZY1 - yy);
        C(y ? 1.f : .05f, y ? .8f : .05f, y ? 0.f : .05f, .95f); rect(ZX0, yy, 5, h); rect(ZX1 - 5, yy, 5, h);
    }
    C(1, .9f, .2f, .9f); textC((ZX0 + ZX1) / 2, 50, "ROBOT CELL", GLUT_BITMAP_HELVETICA_10); textC((ZX0 + ZX1) / 2, 36, "RESTRICTED AREA", GLUT_BITMAP_HELVETICA_10);
}

static void drawWallDecor() {
    // LED board frame
    C(.05f, .05f, .06f); rect(596, 521, 208, 68); C(.3f, .32f, .36f); rect(600, 525, 200, 60); C(.02f, .02f, .03f); rect(604, 529, 192, 52);
    // safety sign
    gradV(835, 518, 100, 48, .05f, .45f, .2f, .1f, .65f, .3f); C(1, 1, 1); textC(885, 546, "SAFETY FIRST", GLUT_BITMAP_HELVETICA_12);
    C(1, 1, 1, .9f); text(843, 526, "Wear helmet & vest", GLUT_BITMAP_HELVETICA_10);
    // warning triangles
    float sx[3] = {200, 575, 880}, sy[3] = {230, 250, 250};
    for (int i = 0; i < 3; i++) {
        C(.1f, .1f, .1f); tri(sx[i] - 24, sy[i] - 18, sx[i] + 24, sy[i] - 18, sx[i], sy[i] + 26);
        C(1, .8f, 0); tri(sx[i] - 19, sy[i] - 14, sx[i] + 19, sy[i] - 14, sx[i], sy[i] + 19);
        C(0, 0, 0); rect(sx[i] - 2, sy[i] - 4, 4, 14); rect(sx[i] - 2, sy[i] - 10, 4, 4);
    }
    // wall clock
    float cx = 330, cy = 545; C(.1f, .1f, .12f); circle(cx, cy, 29); C(.95f, .95f, .95f); circle(cx, cy, 26);
    C(0, 0, 0);
    for (int i = 0; i < 12; i++) { float a = i * PI / 6; thick(cx + 21 * cosf(a), cy + 21 * sinf(a), cx + 25 * cosf(a), cy + 25 * sinf(a), 2); }
    float ma = PI / 2 - fmodf(simTime * 6.f, 360.f) * PI / 180.f, ha = PI / 2 - fmodf(simTime / 10.f, 360.f) * PI / 180.f;
    thick(cx, cy, cx + 20 * cosf(ma), cy + 20 * sinf(ma), 2); thick(cx, cy, cx + 13 * cosf(ha), cy + 13 * sinf(ha), 3.5f);
    // fire extinguisher
    gradH(316, 112, 14, 36, .6f, .05f, .05f, .95f, .25f, .2f); C(.1f, .1f, .1f); rect(319, 148, 8, 6); rect(317, 154, 14, 3);
    C(1, 1, 1); rect(316, 128, 14, 8);
    gradV(374, 138, 18, 26, .6f, .05f, .05f, .9f, .2f, .15f); C(1, 1, 1); rect(378, 148, 10, 4); text(375, 128, "FIRE", GLUT_BITMAP_HELVETICA_10);   // alarm pull station
}

static void drawRacks(bool sign = true) {
    C(0, 0, 0, .14f); rect(26, FLOOR_Y, 276, 190);
    float ux[3] = {30, 160, 292};
    for (int i = 0; i < 3; i++) gradH(ux[i], FLOOR_Y, 8, 188, .08f, .18f, .5f, .2f, .38f, .85f);
    for (int lv = 0; lv < 3; lv++) gradV(30, 140.f + lv * 50 - 6, 270, 7, .88f, .42f, .04f, 1, .68f, .22f);
    for (size_t i = 0; i < rackItems.size() && i < 18; i++) {
        int lv = (int)i / 6, col = (int)i % 6; drawProductBox(40 + col * 42 + 16.f, 140.f + lv * 50 + 15.f, 28, rackItems[i]);
    }
    if (sign) {
        gradV(100, 284, 130, 24, .05f, .3f, .12f, .1f, .5f, .22f); C(1, 1, 1); textC(165, 291, "WAREHOUSE", GLUT_BITMAP_HELVETICA_12);
        C(.2f, .2f, .22f); rect(110, 272, 3, 12); rect(217, 272, 3, 12);
    }
}

static void drawFeeder() {
    gradH(44, FLOOR_Y, 8, 400, .35f, .37f, .4f, .62f, .64f, .68f); gradH(158, FLOOR_Y, 8, 400, .35f, .37f, .4f, .62f, .64f, .68f);
    gradH(80, 700 - 60, 50, 60, .3f, .3f, .33f, .6f, .6f, .65f);
    glBegin(GL_QUADS);
    C(.35f, .38f, .42f); glVertex2f(80, 520); glVertex2f(130, 520);
    C(.6f, .64f, .7f); glVertex2f(175, 640); glVertex2f(35, 640);
    glEnd();
    C(0, 0, 0, .35f); tri(60, 600, 150, 600, 105, 530);
    C(.2f, .22f, .25f); rect(30, 636, 150, 8);
    gradH(80, 470, 50, 52, .35f, .37f, .4f, .65f, .67f, .72f);
    C(.1f, .1f, .12f); rect(80, 470, 50, 4);
    C(.95f, .8f, .1f); rect(80, 520, 50, 4); C(.1f, .1f, .1f); for (float x = 84; x < 126; x += 14) rect(x, 520, 7, 4);
    C(.05f, .25f, .35f); rect(50, 580, 110, 24); C(1, 1, 1); textC(105, 587, "RAW MATERIAL INPUT", GLUT_BITMAP_HELVETICA_10);
}

static void roller(float cx, float cy, float r) {
    C(.07f, .07f, .08f); circle(cx, cy, r); C(.55f, .57f, .62f); circle(cx, cy, r * .55f);
    C(.15f, .15f, .17f); glLineWidth(2); glBegin(GL_LINES);
    for (int k = 0; k < 3; k++) { float a = rollerAng + k * PI / 3; glVertex2f(cx + r * .5f * cosf(a), cy + r * .5f * sinf(a)); glVertex2f(cx - r * .5f * cosf(a), cy - r * .5f * sinf(a)); }
    glEnd();
}
static void drawConveyorLegs(float x0, float x1) {
    for (float lx = x0 + 25; lx < x1 - 20; lx += 95) {
        gradH(lx, FLOOR_Y, 9, 275, .3f, .32f, .36f, .62f, .64f, .68f); C(.2f, .22f, .25f); rect(lx - 5, FLOOR_Y, 19, 5);
        C(.25f, .27f, .3f); if (lx + 95 < x1 - 20) thick(lx + 4, FLOOR_Y + 30, lx + 99, FLOOR_Y + 130, 2.5f);
    }
}
static void drawConveyorBody(float x0, float x1, float off) {
    gradV(x0, 358, x1 - x0, 32, .28f, .3f, .34f, .62f, .64f, .68f);
    texRect(texMetal, x0, 358, x1 - x0, 32, (x1 - x0) / 128.f, .5f, .5f);
    C(.1f, .1f, .12f, .7f); for (float xx = x0 + 20; xx < x1 - 30; xx += 36) rect(xx, 366, 16, 8);
    C(.95f, .8f, .1f); rect(x0, 358, x1 - x0, 3);
    C(.09f, .09f, .1f); rect(x0 + 8, 388, x1 - x0 - 16, 12);
    C(.28f, .28f, .3f); { float o = fmodf(off, 26.f); if (o < 0) o += 26.f; for (float xx = x0 + 8 + o; xx < x1 - 14; xx += 26) rect(xx, 389, 3, 10); }
    C(1, 1, 1, .12f); rect(x0 + 8, 398, x1 - x0 - 16, 2);
    roller(x0 + 8, 388, 12); roller(x1 - 8, 388, 12);
}
static void drawConveyor(float x0, float x1, float off) {
    if (!mode3d) { drawConveyorLegs(x0, x1); drawConveyorBody(x0, x1, off); return; }
    { ZL a(-22); drawConveyorLegs(x0, x1); } { ZL a(22); drawConveyorLegs(x0, x1); }
    slab(x0, 358, x1 - x0, 42, 22, -22, .36f, .38f, .42f);
    slab(x0 + 8, 388, x1 - x0 - 16, 12, 22.5f, -22.5f, .1f, .1f, .11f);
    { ZL a(22); drawConveyorBody(x0, x1, off); }
}
static void c3Legs() {
    for (int k = 0; k < 2; k++) {
        float lx = k ? C3_X1 - 30 : C3_X0 + 14;
        gradH(lx, FLOOR_Y, 8, C3_TOP - 42 - FLOOR_Y, .3f, .32f, .36f, .62f, .64f, .68f); C(.2f, .22f, .25f); rect(lx - 5, FLOOR_Y, 18, 5);
    }
}
static void drawConveyor3(float off) {     // short reject conveyor (moves left)
    const float dy = C3_TOP - BELT_TOP;
    if (!mode3d) { c3Legs(); glPushMatrix(); glTranslatef(0, dy, 0); drawConveyorBody(C3_X0, C3_X1, off); glPopMatrix(); return; }
    { ZL a(-22); c3Legs(); } { ZL a(22); c3Legs(); }
    glPushMatrix(); glTranslatef(0, dy, 0);
    slab(C3_X0, 358, C3_X1 - C3_X0, 42, 22, -22, .36f, .38f, .42f); slab(C3_X0 + 8, 388, C3_X1 - C3_X0 - 16, 12, 22.5f, -22.5f, .1f, .1f, .11f);
    glTranslatef(0, 0, 22); drawConveyorBody(C3_X0, C3_X1, off); glPopMatrix();
}
static void drawGates() {
    for (int d = 0; d < 4; d++) {         // all four trapdoors (reject, C, B, A)
        float gx = GATE_X[d];
        C(.03f, .03f, .04f); rect(gx - 28, 358, 56, 42);
        float open = gateOpen[d];
        glPushMatrix(); glTranslatef(gx - 28, 396, 0); glRotatef(-open * 82.f, 0, 0, 1);
        gradV(0, -8, 56, 8, .22f, .23f, .26f, .5f, .52f, .56f); C(.09f, .09f, .1f); rect(0, -2, 56, 3);
        glPopMatrix();
        C(.95f, .8f, .1f); rect(gx - 30, 358, 3, 42); rect(gx + 27, 358, 3, 42);
    }
}
static void drawPlatform() {
    if (mode3d) { slab(390, 380, 120, 20, 0, -44, .5f, .52f, .56f); slab(412, FLOOR_Y, 76, 210, -2, -40, .22f, .32f, .45f); }
    gradH(394, FLOOR_Y, 10, 292, .3f, .32f, .36f, .62f, .64f, .68f); gradH(496, FLOOR_Y, 10, 292, .3f, .32f, .36f, .62f, .64f, .68f);
    gradV(390, 380, 120, 20, .4f, .42f, .46f, .72f, .74f, .78f); C(.95f, .8f, .1f); rect(390, 380, 120, 3);
    gradV(412, FLOOR_Y, 76, 210, .18f, .28f, .4f, .3f, .42f, .56f);
    C(0, 0, 0, .5f); rect(449, FLOOR_Y, 2, 210); C(.75f, .77f, .8f); rect(441, 190, 4, 22); rect(455, 190, 4, 22);
    C(.02f, .03f, .05f); rect(420, 235, 60, 42);
    C(.9f, .8f, .1f); text(424, 282, "CTRL-01", GLUT_BITMAP_HELVETICA_10);
    gradH(432, 410, 36, 24, .12f, .12f, .14f, .5f, .5f, .55f); gradV(425, 400, 50, 12, .3f, .3f, .34f, .6f, .62f, .66f);
    C(.7f, .72f, .75f); for (int i = 0; i < 4; i++) circle(430 + i * 13.f, 406, 2);
}

static void drawBins(bool front) {
    const char* nm[4] = {"REJECT", "TYPE C", "TYPE B", "TYPE A"};
    float cr[4][3] = {{.85f, .15f, .15f}, {.2f, .75f, .35f}, {.95f, .6f, .15f}, {.2f, .45f, .95f}};
    for (int d = 0; d < 4; d++) {
        float x = BIN_CX[d] - 40;
        if (!front) {
            gradV(x, FLOOR_Y, 80, 95, .06f, .06f, .08f, .15f, .15f, .18f);
            int n = min(binCnt[d], 16);
            for (int i = 0; i < n; i++) drawProductBox(x + 12 + (i % 4) * 18.f, FLOOR_Y + 12 + (i / 4) * 18.f, 16, d == 0 ? 0 : 3 - d, d == 0);
        } else {
            C(cr[d][0], cr[d][1], cr[d][2], .45f); rect(x, FLOOR_Y, 80, 95);
            if (mode3d) { C(cr[d][0], cr[d][1], cr[d][2], .4f); glBegin(GL_QUADS);
                glVertex3f(x, FLOOR_Y, 0); glVertex3f(x, FLOOR_Y + 95, 0); glVertex3f(x, FLOOR_Y + 95, -56); glVertex3f(x, FLOOR_Y, -56);
                glVertex3f(x + 80, FLOOR_Y, 0); glVertex3f(x + 80, FLOOR_Y + 95, 0); glVertex3f(x + 80, FLOOR_Y + 95, -56); glVertex3f(x + 80, FLOOR_Y, -56); glEnd(); }
            C(0, 0, 0, .4f); glLineWidth(1); glBegin(GL_LINES); for (float xx = x + 10; xx < x + 80; xx += 10) { glVertex2f(xx, FLOOR_Y); glVertex2f(xx, FLOOR_Y + 95); } for (float yy = FLOOR_Y + 12; yy < FLOOR_Y + 95; yy += 12) { glVertex2f(x, yy); glVertex2f(x + 80, yy); } glEnd();
            C(cr[d][0] * .6f, cr[d][1] * .6f, cr[d][2] * .6f); rect(x - 3, FLOOR_Y + 93, 86, 6); rect(x - 3, FLOOR_Y, 6, 99); rect(x + 77, FLOOR_Y, 6, 99);
            C(.1f, .1f, .12f); rect(x + 10, FLOOR_Y + 102, 60, 16); C(1, 1, 1); textC(BIN_CX[d], FLOOR_Y + 106, nm[d], GLUT_BITMAP_HELVETICA_10);
        }
    }
}

static void drawScannerBack() { gradH(612, 368, 16, 90, .3f, .32f, .36f, .62f, .64f, .68f); }
static void drawScannerFront() {
    gradV(578, 455, 84, 44, .22f, .24f, .28f, .55f, .57f, .62f); C(.95f, .8f, .1f); rect(578, 455, 84, 3);
    C(.02f, .03f, .05f); rect(586, 466, 40, 22); C(.1f, .1f, .12f); rect(630, 462, 24, 30);
}

static void drawRobot() {
    float ex, ey, elx, ely; fk(ar1, ar2, ex, ey, elx, ely);
    float heat = M[1].st == 2 ? .4f : (M[1].st == 1 && blinkOn(4) ? 1.15f : 1.f);
    C(.08f, .08f, .1f); thick(SX, SY, elx, ely, 28); C(.96f * heat, .45f * heat, .08f * heat); thick(SX, SY, elx, ely, 22);
    C(1, .78f, .45f, .6f); thick(SX, SY, elx, ely, 5);
    C(.08f, .08f, .1f); thick(elx, ely, ex, ey, 22); C(.96f * heat, .45f * heat, .08f * heat); thick(elx, ely, ex, ey, 16);
    C(1, .78f, .45f, .6f); thick(elx, ely, ex, ey, 4);
    C(.1f, .1f, .12f); circle(SX, SY, 19); C(.5f, .52f, .57f); circle(SX, SY, 13); C(.15f, .15f, .17f); circle(SX, SY, 5);
    C(.1f, .1f, .12f); circle(elx, ely, 15); C(.5f, .52f, .57f); circle(elx, ely, 10); C(.15f, .15f, .17f); circle(elx, ely, 4);
    C(.1f, .1f, .12f); circle(ex, ey, 10); C(.6f, .62f, .66f); circle(ex, ey, 6);
    float gap = 50.f - 12.f * grip;
    C(.15f, .16f, .18f); rect(ex - gap / 2 - 6, ey - 5, gap + 12, 8);
    gradH(ex - gap / 2 - 6, ey - 44, 6, 40, .4f, .42f, .46f, .75f, .77f, .8f); gradH(ex + gap / 2, ey - 44, 6, 40, .75f, .77f, .8f, .4f, .42f, .46f);
    C(.05f, .05f, .06f); rect(ex - gap / 2, ey - 44, 3, 16); rect(ex + gap / 2 - 3, ey - 44, 3, 16);
}

static void drawWallShadows() {
    float ex, ey, elx, ely; fk(ar1, ar2, ex, ey, elx, ely);
    const float ox = 26, oy = -20;
    C(0, 0, 0, .13f); rect(C1_X0 + 12, 340, C1_X1 - C1_X0, 42); rect(C2_X0 + 12, 340, C2_X1 - C2_X0, 42); rect(404, 360, 120, 40); rect(426, FLOOR_Y, 76, 200); rect(C3_X0 + 12, C3_TOP - 52, C3_X1 - C3_X0, 42);
    C(0, 0, 0, .18f);
    thick(SX + ox, SY + oy, elx + ox, ely + oy, 24); thick(elx + ox, ely + oy, ex + ox, ey + oy, 18);
    circle(SX + ox, SY + oy, 17); circle(elx + ox, ely + oy, 14);
    for (auto& p : prods) if (p.st == P_GRIP) rect(p.x + ox - PROD_SIZE / 2, p.y + oy - PROD_SIZE / 2, PROD_SIZE, PROD_SIZE);
}
static void drawScene();
static void drawCurtain() {
    bool trip = curtainTrip; float pulse = trip ? (.55f + .45f * sinf(simTime * 14)) : 1.f;
    float xs[2] = {ZX0, ZX1};
    for (int k = 0; k < 2; k++) {
        float x = xs[k];
        if (!mode3d) {
            float pst[2] = {ZY0, ZY1};
            C(1, .1f, .1f, trip ? .38f * pulse : .14f); rect(x - 1.5f, ZY0 + 8, 3, (ZY1 - ZY0) + 48);
            C(1, .35f, .3f, trip ? .95f : .6f);
            for (int i = 0; i < 4; i++) { float yy = ZY0 + 10 + fmodf(simTime * 45 + i * 33, (ZY1 - ZY0) + 40); rect(x - 1.5f, yy, 3, 3); }
            for (int j = 0; j < 2; j++) {
                gradH(x - 4, pst[j], 8, 58, .14f, .15f, .17f, .42f, .44f, .48f);
                if (trip) C(1, .15f, .1f); else C(.2f, 1, .35f);
                circle(x, pst[j] + 50, 3.2f, 10);
            }
        } else {
            float za = 100.f - ZY1, zb = 100.f - ZY0, zz[2] = {za, zb};
            glBegin(GL_QUADS); C(1, .1f, .1f, trip ? .30f * pulse : .10f);
            glVertex3f(x, FLOOR_Y + 6, za); glVertex3f(x, FLOOR_Y + 56, za); glVertex3f(x, FLOOR_Y + 56, zb); glVertex3f(x, FLOOR_Y + 6, zb);
            C(1, .25f, .2f, trip ? .95f : .65f);
            for (int b = 0; b < 3; b++) { float h = FLOOR_Y + 14 + b * 16; glVertex3f(x, h, za); glVertex3f(x, h + 1.6f, za); glVertex3f(x, h + 1.6f, zb); glVertex3f(x, h, zb); }
            glEnd();
            for (int j = 0; j < 2; j++) {
                float z = zz[j]; slab(x - 3, FLOOR_Y, 6, 58, z + 3, z - 3, .32f, .34f, .38f);
                glBegin(GL_QUADS); C(.32f, .34f, .38f);
                glVertex3f(x - 3, FLOOR_Y, z + 3); glVertex3f(x + 3, FLOOR_Y, z + 3); glVertex3f(x + 3, FLOOR_Y + 58, z + 3); glVertex3f(x - 3, FLOOR_Y + 58, z + 3);
                if (trip) C(1, .15f, .1f); else C(.2f, 1, .35f);
                glVertex3f(x - 3, FLOOR_Y + 58.3f, z + 3); glVertex3f(x + 3, FLOOR_Y + 58.3f, z + 3); glVertex3f(x + 3, FLOOR_Y + 58.3f, z - 3); glVertex3f(x - 3, FLOOR_Y + 58.3f, z - 3);
                glEnd();
            }
        }
    }
}
static void drawCharger() {
    float by = fkBaseY() - 2;
    gradH(18, by, 32, 72, .18f, .2f, .24f, .5f, .52f, .56f); C(.95f, .8f, .1f); rect(18, by, 32, 4);
    C(.04f, .06f, .08f); rect(23, by + 34, 22, 26);
    C(1, .85f, .1f); tri(32, by + 58, 42, by + 58, 33, by + 46); tri(34, by + 52, 41, by + 52, 31, by + 38);
    C(1, 1, 1, .85f); text(21, by + 76, "CHARGER", GLUT_BITMAP_HELVETICA_10);
    if (fst == F_CHARGE) {
        float x0 = 50, y0 = by + 30, x1 = fx - 62, y1 = by + 26; C(.05f, .05f, .06f);
        for (int i = 0; i < 12; i++) {
            float t0 = i / 12.f, t1 = (i + 1) / 12.f;
            thick(x0 + (x1 - x0) * t0, y0 + (y1 - y0) * t0 - 12 * sinf(PI * t0), x0 + (x1 - x0) * t1, y0 + (y1 - y0) * t1 - 12 * sinf(PI * t1), 3);
        }
    }
}
static void drawForklift() {
    glPushMatrix(); glTranslatef(fx, mode3d ? FLOOR_Y + 1 : 18, 0); glScalef((float)fdir, 1, 1);
    if (!mode3d) { C(0, 0, 0, .28f); rect(-62, -5, 160, 6); }
    float ly = 30.f + forkH * 220.f - 18.f;
    float mastTop = max(130.f, ly + 48.f);
    gradH(44, 8, 6, mastTop, .15f, .15f, .17f, .5f, .5f, .55f); gradH(60, 8, 6, mastTop, .5f, .5f, .55f, .15f, .15f, .17f);
    gradV(-52, 14, 98, 30, .85f, .62f, .05f, 1, .85f, .2f);
    gradV(-58, 14, 28, 50, .75f, .5f, .02f, .98f, .72f, .1f);
    C(.1f, .1f, .1f); for (int i = 0; i < 4; i++) { glBegin(GL_QUADS); float xx = -58 + i * 7; glVertex2f(xx, 14); glVertex2f(xx + 3.5f, 14); glVertex2f(xx + 10, 30); glVertex2f(xx + 6.5f, 30); glEnd(); }
    C(.12f, .12f, .14f); rect(-22, 44, 24, 6); rect(-24, 44, 5, 24);
    C(.1f, .1f, .12f); rect(-32, 44, 3, 54); rect(18, 44, 3, 54); rect(-36, 96, 60, 4);
    C(.3f, .3f, .34f); glLineWidth(1.2f); glBegin(GL_LINES); for (float xx = -32; xx < 20; xx += 8) { glVertex2f(xx, 96); glVertex2f(xx, 99); } glEnd();
    thick(2, 46, 14, 66, 3); C(.05f, .05f, .05f); circle(14, 66, 6);
    // carriage + forks
    C(.2f, .2f, .22f); rect(40, ly, 30, 6); rect(46, ly, 5, 44);
    gradV(50, ly, 66, 5, .5f, .5f, .55f, .8f, .8f, .85f);
    for (size_t i = 0; i < cargo.size(); i++) drawProductBox(62.f + (i % 3) * 23.f, ly + 16.f + (i / 3) * 23.f, 21, cargo[i]);
    // wheels
    float wxs[2] = {-32, 28};
    for (int k = 0; k < 2; k++) {
        C(.05f, .05f, .06f); circle(wxs[k], 14, 15); C(.55f, .57f, .6f); circle(wxs[k], 14, 8);
        C(.15f, .15f, .17f); glBegin(GL_LINES); for (int s = 0; s < 4; s++) { float a = fWheel + s * PI / 4; glVertex2f(wxs[k] + 7 * cosf(a), 14 + 7 * sinf(a)); glVertex2f(wxs[k] - 7 * cosf(a), 14 - 7 * sinf(a)); } glEnd();
    }
    glPopMatrix();
}

static void drawWorkerAt(float px, float py, int face, float phase, bool moving, int look) {
    glPushMatrix(); glTranslatef(px, mode3d ? FLOOR_Y + 1 : py, 0); glScalef(1.1f * face, 1.1f, 1);
    float sw = moving ? sinf(phase) * 8.f : 0.f;
    if (!mode3d) { C(0, 0, 0, .3f); rect(-12, -3, 24, 4); }
    float vr = look == 0 ? .95f : .1f, vg = look == 0 ? .45f : .65f, vb = look == 0 ? .05f : .3f;
    C(.15f, .25f, .6f); thick(-2, 26, -2 + sw, 4, 6); thick(2, 26, 2 - sw, 4, 6);
    C(.08f, .08f, .08f); rect(-6 + sw, 0, 9, 5); rect(-3 - sw, 0, 9, 5);
    gradH(-8, 24, 16, 22, vr, vg, vb, min(1.f, vr + .05f), min(1.f, vg + .17f), min(1.f, vb + .1f));
    C(.9f, .9f, .7f); rect(-8, 31, 16, 3); rect(-8, 38, 16, 3);
    C(vr, vg, vb); thick(0, 44, -sw * .8f, 28, 5); thick(0, 44, sw * .8f, 28, 5);
    C(.9f, .72f, .55f); circle(-sw * .8f, 27, 3); circle(sw * .8f, 27, 3); circle(1, 51, 6.5f);
    if (look == 0) { C(1, .85f, .05f); circle(1, 54, 7); rect(-7, 52, 17, 3); C(.9f, .75f, .05f); rect(-1, 56, 4, 6); }
    else { C(.95f, .95f, .95f); circle(1, 54, 7); rect(-7, 52, 17, 3); C(.8f, .8f, .8f); rect(-1, 56, 4, 6); }
    glPopMatrix();
    if (look == 0 && safetyPause) { float by = mode3d ? FLOOR_Y + 1 : py; C(1, .1f, .1f, blinkOn(4) ? 1.f : .4f); tri(px - 9, by + 78, px + 9, by + 78, px, by + 94); C(1, 1, 1); rect(px - 1, by + 81, 2, 6); }
}

static void drawProducts() {
    for (auto& p : prods) {
        if (p.st == P_GRIP) continue;
        if (p.st == P_C1 || p.st == P_WAIT || p.st == P_C2) hShadow(p.x, BELT_TOP + 1, 0, 24, 20, .4f);
        else if (p.st == P_C3) hShadow(p.x, C3_TOP + 1, 0, 24, 20, .4f);
        if (p.jam) { glPushMatrix(); glTranslatef(p.x, p.y, 0); glRotatef(14, 0, 0, 1); glTranslatef(-p.x, -p.y, 0); }
        drawProductBox(p.x, p.y, PROD_SIZE, p.type);
        if (p.jam) glPopMatrix();
        if (p.jam && blinkOn(3)) { C(1, .1f, .1f); tri(p.x - 9, p.y + 24, p.x + 9, p.y + 24, p.x, p.y + 40); C(1, 1, 1); rect(p.x - 1, p.y + 27, 2, 6); }
        if (p.scanned && (p.st == P_C2 || p.st == P_C3)) {
            float bx = p.x, by = p.y + PROD_SIZE / 2 + 13;
            if (p.defect) { C(.9f, .1f, .1f); circle(bx, by, 8); C(1, 1, 1); thick(bx - 4, by - 4, bx + 4, by + 4, 2); thick(bx - 4, by + 4, bx + 4, by - 4, 2); }
            else { C(.1f, .75f, .2f); circle(bx, by, 8); C(1, 1, 1); thick(bx - 4, by, bx - 1, by - 3, 2); thick(bx - 1, by - 3, bx + 4, by + 4, 2); }
        }
    }
    for (auto& p : prods) if (p.st == P_GRIP) drawProductBox(p.x, p.y, PROD_SIZE, p.type);
}

static void drawParticles() {
    for (auto& p : parts) {
        ZL zz(p.z); float a = p.life / p.maxlife;
        if (p.kind == 1) { addBlend(); C(1, .75f, .25f, a); circle(p.x, p.y, 2.4f, 8); C(1, .5f, .1f, a * .6f); thick(p.x, p.y, p.x - p.vx * .04f, p.y - p.vy * .04f, 2.f); normBlend(); }
        else if (p.kind == 2) { C(.92f, .94f, .98f, a * .35f); circle(p.x, p.y, p.sz * 1.2f, 14); }
        else if (p.kind == 3) { C(.6f, .8f, 1.f, .75f); thick(p.x, p.y, p.x - p.vx * .035f, p.y - p.vy * .035f, 1.6f); }
        else if (p.kind == 4) { addBlend(); C(1.f, .2f + .6f * a, .05f, a * .65f); circle(p.x, p.y, p.sz, 12); normBlend(); }
        else { C(.3f, .3f, .32f, a * .45f); circle(p.x, p.y, p.sz, 14); }     // kinds 0 and 5 = smoke
    }
}

static void statusRGB(int i, float& r, float& g, float& b, bool& flash) {
    flash = false;
    if (estop) { r = 1; g = .1f; b = .1f; return; }
    if (M[i].st == 2) { r = 1; g = .1f; b = .1f; flash = true; return; }
    if (M[i].st == 1) { r = 1; g = .7f; b = 0; flash = true; return; }
    if (i == 2 && jamAlert) { r = 1; g = .7f; b = 0; flash = true; return; }
    if (i < 3 && safetyPause) { r = 1; g = .7f; b = 0; flash = true; return; }
    if (!simRun) { r = 1; g = .7f; b = 0; return; }
    r = .1f; g = 1; b = .25f;
}

static void drawEmissive() {
    // ceiling lamp light cones
    float lx[5] = {222, 407, 592, 777, 955};
    { ZL zc(-110);
    addBlend();
    for (int i = 0; i < 5; i++) {
        float a = nightMode ? .30f : .05f;
        glBegin(GL_TRIANGLES); C(1, .95f, .75f, a); glVertex2f(lx[i], 672); C(1, .95f, .75f, 0); glVertex2f(lx[i] - 200, FLOOR_Y); glVertex2f(lx[i] + 200, FLOOR_Y); glEnd();
        if (nightMode) { C(1, .95f, .75f, .55f); circle(lx[i], 674, 18); }
    }
    normBlend(); }
    { ZL zc(23);
    // status LEDs on conveyors & robot base
    float lxs[3] = {C1_X0 + 20, 470, C2_X0 + 20}, lys[3] = {374, 404, 374};
    for (int i = 0; i < 3; i++) {
        float r, g, b; bool fl; statusRGB(i, r, g, b, fl); bool on = !fl || blinkOn(3);
        glowLED(lxs[i], lys[i], 4.5f, r, g, b, on);
    }
    }
    { ZL zf(82); float fy0 = mode3d ? FLOOR_Y + 1 : 18.f; float r, g, b; bool fl; statusRGB(3, r, g, b, fl); glowLED(fx - fdir * 38, fy0 + 110, 5, r, g, b, !fl || blinkOn(3)); }
    { ZL za(-30);
    // andon tower (whole factory)
    float ax = 345;
    C(.2f, .2f, .22f); rect(ax - 2, FLOOR_Y, 4, 100); C(.15f, .15f, .17f); rect(ax - 10, FLOOR_Y, 20, 5);
    bool red = estop || anyStop() || fireAlarm, amb = !red && (safetyPause || anyWarn() || proximity || !simRun || fkYield || jamAlert), grn = !red && !amb;
    glowLED(ax, FLOOR_Y + 148, 7, 1, .1f, .1f, red && blinkOn(3)); glowLED(ax, FLOOR_Y + 132, 7, 1, .7f, 0, amb && (blinkOn(2) || !simRun)); glowLED(ax, FLOOR_Y + 116, 7, .1f, 1, .25f, grn);
    }
    { ZL zs(22);
    // scanner
    bool obj = false; for (auto& p : prods) if (p.st == P_C2 && fabsf(p.x - SCAN_X) < 30) obj = true;
    if (obj && active(2)) {
        addBlend(); glBegin(GL_TRIANGLES); C(1, .1f, .1f, .25f); glVertex2f(SCAN_X, 462); C(1, .1f, .1f, .02f); glVertex2f(SCAN_X - 34, 400); glVertex2f(SCAN_X + 34, 400); glEnd();
        float yy = 402 + (0.5f + 0.5f * sinf(simTime * 16)) * 34; C(1, .15f, .15f, .9f); glLineWidth(2.5f); glBegin(GL_LINES); glVertex2f(SCAN_X - 26, yy); glVertex2f(SCAN_X + 26, yy); glEnd();
        normBlend();
    }
    if (scanFlash > 0) glowLED(642, 477, 6, scanBad ? 1.f : .1f, scanBad ? .1f : 1.f, .2f, true); else glowLED(642, 477, 6, 1, .7f, 0, blinkOn(1.5f));
    C(.1f, 1, .3f); text(590, 479, scanFlash > 0 ? fmt("%.1f kg", scanWt) : string("SCAN"), GLUT_BITMAP_HELVETICA_10);
    if (scanFlash > 0) { if (scanBad) C(1, .3f, .2f); text(590, 468, scanBad ? (scanWt < 4.f ? "LOW WT" : "HIGH WT") : "OK", GLUT_BITMAP_HELVETICA_10); }
    }
    { ZL zs(22);
    // cabinet LEDs and waveform
    for (int i = 0; i < 6; i++) glowLED(425 + i * 10.f, 215, 2.5f, i % 2 ? .1f : 1.f, i % 2 ? 1.f : .6f, .2f, blinkOn(1.0f + i * .6f));
    C(.1f, 1, .4f, .9f); glLineWidth(1.5f); glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= 30; i++) glVertex2f(422 + i * 1.9f, 256 + 12 * sinf(i * .6f + simTime * 5 * (active(1) ? 1.f : .2f)) * (0.4f + .6f * M[1].temp / 90.f));
    glEnd();
    }
    // rotating beacon
    bool bc = estop || safetyPause || proximity || anyStop() || collisionFlash > 0 || jamAlert || fireAlarm; bool bred = estop || anyStop() || collisionFlash > 0 || fireAlarm;
    C(.15f, .15f, .17f); rect(440, 300, 20, 6);
    float br = 1.f, bg = bred ? .1f : .65f, bb = 0.f; if (!bc) { br = .4f; bg = .4f; bb = .1f; }
    C(br * (bc ? 1 : .4f), bg * (bc ? 1 : .4f), bb); circle(450, 312, 9);
    if (bc) {
        float a = simTime * 8; addBlend(); glBegin(GL_TRIANGLES); C(br, bg, bb, .5f); glVertex2f(450, 312);
        C(br, bg, bb, 0); glVertex2f(450 + 110 * cosf(a - .25f), 312 + 110 * sinf(a - .25f)); glVertex2f(450 + 110 * cosf(a + .25f), 312 + 110 * sinf(a + .25f)); glEnd(); normBlend();
    }
    { ZL zb(-118);
    // LED production board
    C(1, .65f, .05); text(612, 567, fmt("ACCEPTED %3d   REJECT %3d", nAccepted, nRejected), GLUT_BITMAP_HELVETICA_12);
    C(.4f, .8f, 1); text(612, 552, fmt("TYPE A %d   B %d   C %d", nType[0], nType[1], nType[2]), GLUT_BITMAP_HELVETICA_12);
    int sec = (int)(simTime - safeSince); C(.2f, 1, .4f); text(612, 537, fmt("ACCIDENT-FREE  %02d:%02d", sec / 60, sec % 60), GLUT_BITMAP_HELVETICA_12);
    }
    // forklift strobe
    { ZL zf(82); float by = fkBaseY();
      if (fkMoving()) glowLED(fx - fdir * 18, by + 104, 4, 1, .6f, 0, blinkOn(4));
      float bx = fx - 14, byy = by + 114; C(0, 0, 0, .6f); rect(bx - 1, byy - 1, 30, 11);      // battery icon above the forklift
      if (fkBat < 25) C(.95f, .2f, .15f); else if (fkBat < 50) C(1, .7f, 0); else C(.2f, .85f, .35f);
      rect(bx, byy, 28 * fkBat / 100.f, 9); C(1, 1, 1, .8f); rect(bx + 28, byy + 2.5f, 2, 4);
      bool ch = fst == F_CHARGE; glowLED(35, by + 68, 3.5f, ch ? 1.f : .2f, ch ? .7f : 1.f, ch ? 0.f : .3f, !ch || blinkOn(2)); }
    if (fireM >= 0 && fireInt > 0) {
        ZL zq(22); addBlend(); float fl = .8f + .2f * sinf(simTime * 20);
        C(1, .45f, .1f, .3f * fireInt * fl); circle(FIRE_X[fireM], FIRE_Y[fireM] + 20, 70 * fireInt, 24);
        C(1, .8f, .3f, .25f * fireInt); circle(FIRE_X[fireM], FIRE_Y[fireM] + 15, 30 * fireInt, 20); normBlend();
    }
    if (fireAlarm && blinkOn(2.5f)) { C(1, 0, 0, .10f); if (mode3d) { ZL zw(110); rect(-3000, -3000, 7000, 7000); } else rect(0, 0, FACT_W, 720); }
    { ZL zb(-118); if (fireAlarm) glowLED(383, 168, 3.5f, 1, .1f, .1f, blinkOn(4)); }
}

static void drawScene() {
    { ZL a(-120); drawBackground(true, !mode3d); drawWallDecor(); }
    if (mode3d) drawFloor3D();
    drawHazardZone();
    { ZL a(-117); drawWallShadows(); }
    hShadow(165, FLOOR_Y, -65, 150, 45, .30f); hShadow(240, FLOOR_Y, 0, 170, 45, .25f); hShadow(700, FLOOR_Y, 0, 260, 45, .25f); hShadow(450, FLOOR_Y, 0, 70, 40, .30f);
    for (int d = 0; d < 4; d++) hShadow(BIN_CX[d], FLOOR_Y, 0, 62, 40, .35f);
    if (mode3d) { ZL a(-85); drawRacks(false); }
    { ZL a(-45); drawRacks(); }
    { ZL a(-40); drawFeeder(); }
    drawConveyor(C1_X0, C1_X1, beltOff1);
    { ZL a(22); drawPlatform(); }
    drawConveyor(C2_X0, C2_X1, beltOff2);
    drawConveyor3(-beltOff2);
    { ZL a(22); drawGates(); }
    { ZL a(-22); drawScannerBack(); }
    { ZL a(-28); drawBins(false); }
    { ZL a(0); drawProducts(); }
    { ZL a(28); drawBins(true); }
    { ZL a(22); drawScannerFront(); }
    if (mode3d) { { ZL a(-9); drawRobot(); } { ZL a(9); drawRobot(); } } else drawRobot();
    drawCurtain(); { ZL a(82); drawCharger(); }
    if (mode3d) {
        hShadow(fx, FLOOR_Y, 82, 75, 36, .4f); { ZL a(69); drawForklift(); } { ZL a(95); drawForklift(); }
        hShadow(wx, FLOOR_Y, 100 - wy, 16, 9, .45f); { ZL a(100 - wy); drawWorkerAt(wx, wy, wFace, wPhase, wMoving, 0); }
        hShadow(aiX, FLOOR_Y, 100 - aiY, 16, 9, .45f); { ZL a(100 - aiY); drawWorkerAt(aiX, aiY, aiFace, aiPhase, aiMoving, 1); }
    } else { drawForklift(); drawWorkerAt(aiX, aiY, aiFace, aiPhase, aiMoving, 1); drawWorkerAt(wx, wy, wFace, wPhase, wMoving, 0); }
    drawParticles();
    if (nightMode) { C(.01f, .02f, .1f, .52f); if (mode3d) { ZL a(110); rect(-3000, -3000, 7000, 7000); } else rect(0, 0, FACT_W, 720); }
    drawEmissive();
}

