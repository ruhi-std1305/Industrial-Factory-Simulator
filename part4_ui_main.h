// ------------------------------ dashboard ----------------------------
struct Btn { float x, y, w, h; };
static const float BX = FACT_W + 14;
static Btn btns[3] = {{BX, 70, 88, 26}, {BX + 95, 70, 88, 26}, {BX + 190, 70, 88, 26}};
static Btn tabs[3] = {{FACT_W + 14, 690, 88, 26}, {FACT_W + 106, 690, 88, 26}, {FACT_W + 198, 690, 84, 26}};
static Btn scStop = {FACT_W + 14, 222, 124, 24};
static Btn scBtn(int i) { Btn b = {FACT_W + 14.f, 594.f - i * 34.f, 272.f, 30.f}; return b; }
static bool hit(const Btn& b, float x, float y) { return x >= b.x && x <= b.x + b.w && y >= b.y && y <= b.y + b.h; }
static void frame(float x, float y, float w, float h) { glBegin(GL_LINE_LOOP); glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x + w, y + h); glVertex2f(x, y + h); glEnd(); }

static void sec(float x, float y, const char* t) { C(.4f, .7f, 1); text(x, y, t, GLUT_BITMAP_HELVETICA_12); C(.2f, .35f, .6f, .8f); rect(x, y - 5, 268, 1); }
static void drawGauge(float cx, float cy, float r, float val, float vmax) {
    C(.03f, .04f, .06f); glBegin(GL_TRIANGLE_FAN); glVertex2f(cx, cy); for (int i = 0; i <= 30; i++) { float a = PI * i / 30; glVertex2f(cx + r * cosf(a), cy + r * sinf(a)); } glEnd();
    float seg[4] = {0, .6f, .85f, 1}; float col[3][3] = {{.1f, .8f, .3f}, {1, .7f, 0}, {.95f, .15f, .1f}};
    for (int s = 0; s < 3; s++) { C(col[s][0], col[s][1], col[s][2]); ring(cx, cy, r - 12, r - 5, PI - seg[s + 1] * PI, PI - seg[s] * PI, 16); }
    C(.7f, .75f, .85f); glLineWidth(1); glBegin(GL_LINES);
    for (int i = 0; i <= 10; i++) { float a = PI - PI * i / 10; glVertex2f(cx + (r - 4) * cosf(a), cy + (r - 4) * sinf(a)); glVertex2f(cx + (r - 1) * cosf(a), cy + (r - 1) * sinf(a)); } glEnd();
    float a = PI - clampf(val / vmax, 0, 1) * PI;
    C(1, .3f, .2f); thick(cx, cy, cx + (r - 8) * cosf(a), cy + (r - 8) * sinf(a), 3); C(.8f, .8f, .85f); circle(cx, cy, 5);
}

static float calcA() { return tTotal > 1.f ? clampf(tRun / tTotal, 0, 1) : 1.f; }
static float calcP() { return idealUnits >= 1.f ? clampf(nProduced / idealUnits, 0, 1) : 1.f; }
static float calcQ() { int t = nAccepted + nRejected; return t > 0 ? (float)nAccepted / t : 1.f; }
static void colOEE(float v) { if (v >= .85f) C(.2f, .85f, .4f); else if (v >= .6f) C(1, .75f, .15f); else C(.95f, .3f, .25f); }

static void drawAnalytics(float PX, float PR) {
    float A = calcA(), P = calcP(), Q = calcQ(), O = A * P * Q;
    sec(PX, 632, "OEE - EQUIPMENT EFFECTIVENESS");
    float cx = PX + 42, cy = 584;
    C(.15f, .17f, .22f); ring(cx, cy, 30, 40, 0, 2 * PI, 40);
    colOEE(O); ring(cx, cy, 30, 40, PI / 2 - 2 * PI * O, PI / 2, 40);
    C(1, 1, 1); textC(cx, cy - 6, fmt("%.0f%%", O * 100), GLUT_BITMAP_HELVETICA_18);
    const char* nm3[3] = {"Availability (uptime)", "Performance (output)", "Quality (good items)"}; float vv[3] = {A, P, Q};
    for (int i = 0; i < 3; i++) {
        float y = 610 - i * 22; C(.75f, .82f, .92f); text(PX + 92, y, nm3[i], GLUT_BITMAP_HELVETICA_10);
        colOEE(vv[i]); textR(PX + 262, y, fmt("%.0f%%", vv[i] * 100), GLUT_BITMAP_HELVETICA_10);
        C(.15f, .17f, .22f); rect(PX + 92, y - 9, 170, 6); colOEE(vv[i]); rect(PX + 92, y - 9, 170 * vv[i], 6);
    }
    C(.55f, .65f, .8f); text(PX, 534, "OEE = Availability x Performance x Quality", GLUT_BITMAP_HELVETICA_10);
    text(PX, 522, "World class: 85%+   (green >= 85, amber >= 60)", GLUT_BITMAP_HELVETICA_10);

    sec(PX, 506, "PRODUCTION PER 10 SECONDS");
    vector<pair<int, int> > cols; size_t st0 = chartB.size() > 11 ? chartB.size() - 11 : 0;
    for (size_t i = st0; i < chartB.size(); i++) cols.push_back(chartB[i]);
    cols.push_back(make_pair(nAccepted - lastAcc, nRejected - lastRej));
    int maxv = 3; for (auto& c : cols) maxv = max(maxv, c.first + c.second);
    float px0 = PX + 22, px1 = PR - 2, py0 = 394, py1 = 494, sw = (px1 - px0) / 12.f;
    C(.03f, .04f, .06f); rect(px0 - 2, py0 - 2, px1 - px0 + 4, py1 - py0 + 12);
    for (int g = 0; g <= 2; g++) {
        float yy = py0 + (py1 - py0) * g / 2.f; C(.25f, .32f, .45f, .8f); rect(px0, yy, px1 - px0, 1);
        C(.6f, .7f, .85f); textR(px0 - 4, yy - 3, fmt("%d", maxv * g / 2), GLUT_BITMAP_HELVETICA_10);
    }
    size_t off = 12 - cols.size();
    for (size_t i = 0; i < cols.size(); i++) {
        float x = px0 + (off + i) * sw + 2, bw = sw - 4; float al = (i == cols.size() - 1) ? .5f : 1.f;
        float ha = (float)cols[i].first / maxv * (py1 - py0), hr = (float)cols[i].second / maxv * (py1 - py0);
        C(.2f, .8f, .4f, al); rect(x, py0, bw, ha); C(.95f, .25f, .2f, al); rect(x, py0 + ha, bw, hr);
    }
    C(.6f, .7f, .85f); text(px0, 381, "-2 min", GLUT_BITMAP_HELVETICA_10); textR(px1, 381, "now", GLUT_BITMAP_HELVETICA_10);
    C(.2f, .8f, .4f); rect(PX, 367, 8, 8); C(.75f, .82f, .92f); text(PX + 12, 367, "Accepted", GLUT_BITMAP_HELVETICA_10);
    C(.95f, .25f, .2f); rect(PX + 75, 367, 8, 8); C(.75f, .82f, .92f); text(PX + 87, 367, "Rejected", GLUT_BITMAP_HELVETICA_10);
    C(.5f, .55f, .6f); rect(PX + 150, 367, 8, 8); C(.75f, .82f, .92f); text(PX + 162, 367, "Current 10 s (live)", GLUT_BITMAP_HELVETICA_10);

    // ---- plant mini-map ----
    sec(PX, 352, "PLANT MAP (live)");
    float bx = PX, by = 150, bw = 268, bh = 190, sx = bw / 980.f;
    C(.04f, .05f, .07f); rect(bx, by, bw, bh); C(.2f, .3f, .5f); frame(bx, by, bw, bh);
    auto MX = [&](float x) { return bx + x * sx; };
    float yA = by + bh - 34, yC3 = by + bh - 66, yB = by + bh - 100, fy0 = by + 8, fh = 56;
    // floor band: forklift lane + walkway
    C(.14f, .15f, .18f); rect(bx + 2, fy0, bw - 4, fh);
    C(.9f, .75f, .1f, .55f); for (float x = bx + 4; x < bx + bw - 4; x += 8) rect(x, fy0 + fh * 48.f / 90.f, 4, 1);
    C(.6f, .7f, .85f, .6f); text(bx + 4, fy0 + 2, "FORKLIFT LANE", GLUT_BITMAP_HELVETICA_10); text(bx + 4, fy0 + fh - 11, "WALKWAY", GLUT_BITMAP_HELVETICA_10);
    // restricted zone + light curtain
    C(1, .15f, .1f, safetyPause ? .3f + .15f * sinf(simTime * 8) : .15f); rect(MX(ZX0), fy0, (ZX1 - ZX0) * sx, fh);
    C(.95f, .8f, .1f, .9f); frame(MX(ZX0), fy0, (ZX1 - ZX0) * sx, fh);
    C(1, .2f, .2f, curtainTrip ? 1.f : .5f); rect(MX(ZX0) - 1, fy0, 2, fh); rect(MX(ZX1) - 1, fy0, 2, fh);
    // charger
    C(.95f, .8f, .1f); rect(MX(18), fy0 + 4, 8, 14);
    // machine line
    C(.45f, .47f, .52f); rect(MX(40), yA - 6, 100 * sx, 14);
    rect(MX(C1_X0), yA - 3, (C1_X1 - C1_X0) * sx, 6); rect(MX(C2_X0), yA - 3, (C2_X1 - C2_X0) * sx, 6); rect(MX(C3_X0), yC3 - 3, (C3_X1 - C3_X0) * sx, 6);
    C(.6f, .62f, .68f); rect(MX(390), yA - 6, 120 * sx, 14);
    C(1, .2f, .2f); rect(MX(SCAN_X) - 1, yA - 7, 2, 14);
    // robot arm (plan view)
    { float ex, ey, ax, ay; fk(ar1, ar2, ex, ey, ax, ay); float ry = yA + 14;
      C(.95f, .45f, .1f); thick(MX(450), ry, MX(ex), ry, 2.5f); circle(MX(450), ry, 4.f, 12); C(1, 1, 1); circle(MX(ex), ry, 2.6f, 8); }
    // warehouse + bins
    C(.35f, .22f, .08f); rect(MX(30), yB - 6, 270 * sx, 34);
    C(.95f, .6f, .1f, .8f); rect(MX(30), yB - 6, 270 * sx * clampf(rackItems.size() / 18.f, 0, 1), 34);
    C(.95f, .85f, .7f); frame(MX(30), yB - 6, 270 * sx, 34); text(MX(30) + 4, yB + 8, "WAREHOUSE", GLUT_BITMAP_HELVETICA_10);
    float bc[4][3] = {{.85f, .15f, .15f}, {.2f, .75f, .35f}, {.95f, .6f, .15f}, {.2f, .45f, .95f}};
    for (int d = 0; d < 4; d++) {
        C(bc[d][0] * .7f, bc[d][1] * .7f, bc[d][2] * .7f); rect(MX(BIN_CX[d] - 40), yB, 80 * sx, 14); C(bc[d][0], bc[d][1], bc[d][2]); frame(MX(BIN_CX[d] - 40), yB, 80 * sx, 14);
        C(1, 1, 1); textC(MX(BIN_CX[d]), yB + 3, fmt("%d", binCnt[d]), GLUT_BITMAP_HELVETICA_10);
    }
    // products
    for (auto& pr : prods) {
        if (pr.st == P_DROP || pr.st == P_FALL || pr.st == P_DONE) continue;
        float py = (pr.st == P_C3) ? yC3 : yA;
        if (pr.defect) C(.95f, .2f, .2f); else if (pr.type == 0) C(.3f, .58f, .95f); else if (pr.type == 1) C(.98f, .7f, .3f); else C(.2f, .8f, .4f);
        circle(MX(pr.x), py, 2.4f, 8);
    }
    // forklift, workers
    { float fyy = fy0 + fh * 20.f / 90.f, X = MX(fx);
      C(.98f, .8f, .1f); rect(X - 12, fyy - 4, 24, 8); C(.75f, .75f, .8f); thick(X + fdir * 12, fyy, X + fdir * 21, fyy, 2.f);
      if (!cargo.empty()) { C(1, 1, 1); circle(X, fyy, 2.f, 6); } }
    C(1, 1, 1); circle(MX(wx), fy0 + fh * wy / 90.f, 4.6f, 12); C(.98f, .5f, .1f); circle(MX(wx), fy0 + fh * wy / 90.f, 3.4f, 12);
    C(1, 1, 1); circle(MX(aiX), fy0 + fh * aiY / 90.f, 4.6f, 12); C(.2f, .85f, .4f); circle(MX(aiX), fy0 + fh * aiY / 90.f, 3.4f, 12);
    C(.98f, .5f, .1f); circle(PX + 5, 139, 3.5f, 10); C(.75f, .82f, .92f); text(PX + 12, 135, "You", GLUT_BITMAP_HELVETICA_10);
    C(.2f, .85f, .4f); circle(PX + 52, 139, 3.5f, 10); C(.75f, .82f, .92f); text(PX + 59, 135, "AI worker", GLUT_BITMAP_HELVETICA_10);
    C(.98f, .8f, .1f); rect(PX + 122, 135, 10, 8); C(.75f, .82f, .92f); text(PX + 136, 135, "Forklift", GLUT_BITMAP_HELVETICA_10);
    C(.95f, .2f, .2f); circle(PX + 188, 139, 3.f, 8); C(.75f, .82f, .92f); text(PX + 195, 135, "Defect", GLUT_BITMAP_HELVETICA_10);
}

static void drawScenarios(float PX, float PR) {
    sec(PX, 632, "DEMO SCENARIOS  (click or F1-F8)");
    for (int i = 0; i < (int)scenarios.size(); i++) {
        Btn b = scBtn(i); bool run = (i == scenId);
        if (run) gradV(b.x, b.y, b.w, b.h, .1f, .35f, .2f, .15f, .55f, .3f); else gradV(b.x, b.y, b.w, b.h, .12f, .14f, .2f, .17f, .2f, .28f);
        C(.3f, .5f, .9f, run ? .95f : .4f); frame(b.x, b.y, b.w, b.h);
        C(.2f, .45f, .85f); rect(b.x + 4, b.y + 6, 28, 18); C(1, 1, 1); textC(b.x + 18, b.y + 11, fmt("F%d", i + 1), GLUT_BITMAP_HELVETICA_10);
        C(1, 1, 1); text(b.x + 40, b.y + 17, scenarios[i].name);
        C(.6f, .7f, .85f); text(b.x + 40, b.y + 5, scenarios[i].desc, GLUT_BITMAP_HELVETICA_10);
        if (run) { C(.4f, 1, .55f); textR(b.x + b.w - 6, b.y + 17, "RUNNING", GLUT_BITMAP_HELVETICA_10); }
    }
    sec(PX, 338, "NOW RUNNING");
    if (scenId >= 0) {
        Scen& sc = scenarios[scenId]; float dur = sc.steps.back().t;
        C(1, 1, 1); text(PX, 318, fmt("%d. %s", scenId + 1, sc.name));
        string m = scenText; string l1 = m, l2;
        if (m.size() > 44) { size_t cut = m.rfind(' ', 44); if (cut == string::npos) cut = 44; l1 = m.substr(0, cut); l2 = m.substr(cut + 1); }
        C(.7f, .9f, 1); text(PX, 302, l1, GLUT_BITMAP_HELVETICA_10); text(PX, 289, l2.substr(0, 46), GLUT_BITMAP_HELVETICA_10);
        C(.15f, .17f, .22f); rect(PX, 268, 268, 8); C(.3f, .7f, 1); rect(PX, 268, 268 * clampf(scenClock / dur, 0, 1), 8);
        C(.6f, .7f, .85f); text(PX, 254, fmt("%02d:%02d / %02d:%02d", (int)scenClock / 60, (int)scenClock % 60, (int)dur / 60, (int)dur % 60), GLUT_BITMAP_HELVETICA_10);
        gradV(scStop.x, scStop.y, scStop.w, scStop.h, .55f, .05f, .05f, .9f, .15f, .1f); C(1, 1, 1, .5f); frame(scStop.x, scStop.y, scStop.w, scStop.h);
        C(1, 1, 1); textC(scStop.x + scStop.w / 2, scStop.y + 8, "STOP DEMO (F9)", GLUT_BITMAP_HELVETICA_10);
    } else {
        C(.6f, .7f, .85f); text(PX, 318, "No scenario running - pick one above.");
    }
    C(.5f, .58f, .72f);
    text(PX, 190, "Each demo resets the plant, then runs a timed", GLUT_BITMAP_HELVETICA_10);
    text(PX, 177, "script (speed, faults, worker walk, camera)", GLUT_BITMAP_HELVETICA_10);
    text(PX, 164, "with narration. The keyboard still works.", GLUT_BITMAP_HELVETICA_10);
    text(PX, 151, "F9 stops the demo and restores your view.", GLUT_BITMAP_HELVETICA_10);
}

static void drawDashboard() {
    const float X = FACT_W, PX = X + 16, PR = X + 284;
    gradV(X, 0, 300, 720, .07f, .08f, .11f, .13f, .14f, .18f); C(.2f, .45f, .85f); rect(X, 0, 2, 720);
    const char* tn[3] = {"LIVE", "ANALYTICS", "SCENARIOS"};
    for (int i = 0; i < 3; i++) {
        Btn& t = tabs[i];
        if (i == dashTab) gradV(t.x, t.y, t.w, t.h, .1f, .3f, .65f, .2f, .5f, .95f); else gradV(t.x, t.y, t.w, t.h, .1f, .11f, .15f, .15f, .17f, .22f);
        C(1, 1, 1, .4f); frame(t.x, t.y, t.w, t.h); C(1, 1, 1, i == dashTab ? 1.f : .6f); textC(t.x + t.w / 2, t.y + 9, tn[i], GLUT_BITMAP_HELVETICA_12);
    }
    C(.5f, .6f, .75f); text(PX, 676, "Intelligent Safety & Automation Simulator   [TAB]", GLUT_BITMAP_HELVETICA_10);
    string st; float r, g, b;
    if (fireAlarm) { st = "FIRE ALARM"; r = .85f; g = .1f; b = .1f; }
    else if (estop) { st = "EMERGENCY STOP"; r = .85f; g = .1f; b = .1f; }
    else if (anyStop()) { st = "MACHINE FAULT"; r = .85f; g = .1f; b = .1f; }
    else if (safetyPause) { st = "SAFETY HALT"; r = .9f; g = .6f; b = 0; }
    else if (jamAlert) { st = "CONVEYOR JAM"; r = .9f; g = .6f; b = 0; }
    else if (!simRun) { st = "PAUSED"; r = .9f; g = .6f; b = 0; }
    else if (anyWarn()) { st = "RUNNING - WARNING"; r = .9f; g = .6f; b = 0; }
    else { st = "SYSTEM RUNNING"; r = .1f; g = .6f; b = .25f; }
    float pu = (estop || anyStop() || fireAlarm) ? (.65f + .35f * sinf(simTime * 8)) : 1.f;
    C(r * pu, g * pu, b * pu); rect(PX - 2, 646, 272, 26); C(1, 1, 1); textC(X + 150, 653, st, GLUT_BITMAP_HELVETICA_18);
    if (dashTab == 0) {
    sec(PX, 632, "PRODUCTION");
    int tot = nAccepted + nRejected; float rate = (float)scanTimes.size() * 60.f / min(60.f, max(simTime, 5.f));
    const char* lb[6] = {"Produced", "Accepted", "Rejected", "Quality rate", "Delivered to warehouse", "Throughput /min"};
    string vl[6] = {fmt("%d", nProduced), fmt("%d", nAccepted), fmt("%d", nRejected), tot ? fmt("%.0f %%", 100.f * nAccepted / tot) : string("--"), fmt("%d", nDelivered), fmt("%.1f", rate)};
    for (int i = 0; i < 6; i++) { float y = 614 - i * 17; C(.7f, .78f, .9f); text(PX, y, lb[i]); C(1, 1, 1); textR(PR, y, vl[i]); }
    C(.7f, .78f, .9f); text(PX, 506, fmt("Speed  x%.2f", speedF)); C(.15f, .17f, .22f); rect(PX + 100, 505, 168, 9);
    C(.2f, .6f, 1); rect(PX + 100, 505, 168 * speedF / 3.f, 9);
    sec(PX, 484, "MACHINE STATUS & TEMPERATURE");
    for (int i = 0; i < 4; i++) {
        float y = 464 - i * 30; Machine& m = M[i];
        const char* s; float cr, cg, cb;
        if (fireAlarm) { s = "FIRE ALARM"; cr = 1; cg = .2f; cb = .2f; }
        else if (estop) { s = "E-STOP"; cr = 1; cg = .2f; cb = .2f; }
        else if (m.st == 2) { s = "OVERHEAT"; cr = 1; cg = .2f; cb = .2f; }
        else if (m.st == 1) { s = "WARNING"; cr = 1; cg = .7f; cb = 0; }
        else if (i == 2 && jamAlert) { s = "JAMMED"; cr = 1; cg = .7f; cb = 0; }
        else if (i == 3 && fst == F_CHARGE) { s = "CHARGING"; cr = .4f; cg = .8f; cb = 1.f; }
        else if (i < 3 && safetyPause) { s = "HALTED"; cr = 1; cg = .7f; cb = 0; }
        else if (!simRun) { s = "PAUSED"; cr = 1; cg = .7f; cb = 0; }
        else { s = "RUNNING"; cr = .2f; cg = 1; cb = .4f; }
        C(.85f, .9f, 1); text(PX, y, m.name); C(cr, cg, cb); text(PX + 80, y, s);
        if (m.eta >= 0 && m.eta < 90.f) { if (m.eta < 20.f) C(1, .35f, .25f); else C(1, .75f, .2f); text(PX + 138, y, fmt("STOP in %ds", (int)m.eta + 1), GLUT_BITMAP_HELVETICA_10); }
        if (m.maint) { C(1, .7f, .1f); text(PX + 205, y, "SERVICE", GLUT_BITMAP_HELVETICA_10); }
        C(1, 1, 1); textR(PR, y, fmt("%.0f C", m.temp));
        C(.15f, .17f, .22f); rect(PX, y - 13, 268, 6);
        float f = clampf((m.temp - 20) / 80.f, 0, 1);
        if (m.temp >= STOP_T) C(.95f, .15f, .1f); else if (m.temp >= WARN_T) C(1, .7f, 0); else C(.15f, .8f, .35f);
        rect(PX, y - 13, 268 * f, 6);
        C(1, 1, 1, .6f); rect(PX + 268 * (WARN_T - 20) / 80, y - 14, 1, 8); rect(PX + 268 * (STOP_T - 20) / 80, y - 14, 1, 8);
    }
    sec(PX, 340, "POWER CONSUMPTION");
    drawGauge(X + 78, 272, 52, totalPower, 40.f);
    C(1, 1, 1); textC(X + 78, 252, fmt("%.1f kW", totalPower), GLUT_BITMAP_HELVETICA_12);
    C(.03f, .04f, .06f); rect(X + 150, 258, 134, 68); C(.2f, .3f, .45f); glLineWidth(1); glBegin(GL_LINE_LOOP); glVertex2f(X + 150, 258); glVertex2f(X + 284, 258); glVertex2f(X + 284, 326); glVertex2f(X + 150, 326); glEnd();
    C(.3f, .9f, 1); glLineWidth(1.6f); glBegin(GL_LINE_STRIP);
    for (size_t i = 0; i < powerHist.size(); i++) glVertex2f(X + 150 + 134.f * i / 100.f, 258 + 66 * clampf(powerHist[i] / 40.f, 0, 1));
    glEnd();
    C(.5f, .6f, .75f); text(X + 154, 316, "history", GLUT_BITMAP_HELVETICA_10);
    sec(PX, 236, "ALERTS & EVENT LOG");
    for (size_t i = 0; i < logs.size() && i < 5; i++) {
        float y = 220 - i * 13; int l = logs[i].lvl;
        if (l == 2) C(1, .3f, .3f); else if (l == 1) C(1, .75f, .2f); else C(.75f, .85f, .95f);
        string s = logs[i].s; if (s.size() > 46) s = s.substr(0, 46); text(PX, y, s, GLUT_BITMAP_HELVETICA_10);
    }
    sec(PX, 152, "SAFETY & PREDICTION");
    C(.7f, .78f, .9f); text(PX, 136, "Light curtain", GLUT_BITMAP_HELVETICA_10);
    if (curtainTrip) { C(1, .3f, .3f); text(PX + 70, 136, "TRIPPED", GLUT_BITMAP_HELVETICA_10); } else { C(.3f, 1, .5f); text(PX + 70, 136, "ARMED", GLUT_BITMAP_HELVETICA_10); }
    C(.7f, .78f, .9f); text(PX + 140, 136, "Fire system", GLUT_BITMAP_HELVETICA_10);
    if (fireAlarm) { C(1, .3f, .3f); text(PX + 205, 136, sprinklers ? "SPRINKLERS" : "ALARM", GLUT_BITMAP_HELVETICA_10); } else { C(.3f, 1, .5f); text(PX + 205, 136, "CLEAR", GLUT_BITMAP_HELVETICA_10); }
    C(.7f, .78f, .9f); text(PX, 123, "Forklift battery", GLUT_BITMAP_HELVETICA_10);
    C(.15f, .17f, .22f); rect(PX + 78, 122, 100, 8);
    if (fkBat < 25) C(.95f, .2f, .15f); else if (fkBat < 50) C(1, .7f, 0); else C(.2f, .85f, .35f);
    rect(PX + 78, 122, 100 * clampf(fkBat, 0, 100) / 100.f, 8);
    C(1, 1, 1); text(PX + 184, 123, fmt("%d%%", (int)fkBat), GLUT_BITMAP_HELVETICA_10);
    if (fst == F_CHARGE) { C(.4f, .8f, 1.f); text(PX + 218, 123, "CHARGING", GLUT_BITMAP_HELVETICA_10); } else if (fkBat < 25) { C(1, .3f, .25f); text(PX + 218, 123, "LOW", GLUT_BITMAP_HELVETICA_10); }
    int bi = -1; for (int i = 0; i < 4; i++) if (M[i].eta >= 0 && M[i].eta < 90.f && (bi < 0 || M[i].eta < M[bi].eta)) bi = i;
    string mt; for (int i = 0; i < 4; i++) if (M[i].maint) mt += string(mt.empty() ? "" : ", ") + M[i].name;
    if (bi >= 0) { if (M[bi].eta < 20.f) C(1, .35f, .25f); else C(1, .75f, .2f); text(PX, 108, fmt("Predict: %s shutdown in %ds (press -)", M[bi].name, (int)M[bi].eta + 1), GLUT_BITMAP_HELVETICA_10); }
    else if (!mt.empty()) { C(1, .75f, .2f); text(PX, 108, ("Service due: " + mt + " (M)").substr(0, 46), GLUT_BITMAP_HELVETICA_10); }
    else { C(.4f, 1, .55f); text(PX, 108, "Predictive check: all machines stable", GLUT_BITMAP_HELVETICA_10); }
    } else if (dashTab == 1) drawAnalytics(PX, PR);
    else drawScenarios(PX, PR);
    const char* bl[3] = {simRun ? "PAUSE" : "START", "E-STOP", "RESET"};
    for (int i = 0; i < 3; i++) {
        Btn& bt = btns[i];
        if (i == 1) gradV(bt.x, bt.y, bt.w, bt.h, .55f, .05f, .05f, .9f, .15f, .1f); else if (i == 0) gradV(bt.x, bt.y, bt.w, bt.h, .1f, .3f, .6f, .2f, .5f, .9f); else gradV(bt.x, bt.y, bt.w, bt.h, .1f, .45f, .2f, .2f, .7f, .35f);
        C(1, 1, 1, .5f); glBegin(GL_LINE_LOOP); glVertex2f(bt.x, bt.y); glVertex2f(bt.x + bt.w, bt.y); glVertex2f(bt.x + bt.w, bt.y + bt.h); glVertex2f(bt.x, bt.y + bt.h); glEnd();
        C(1, 1, 1); textC(bt.x + bt.w / 2, bt.y + 8, bl[i]);
    }
    C(.5f, .58f, .72f);
    const char* hp[4] = {"SPACE Pause  E E-Stop  R Restart  TAB Next tab", "+/- Speed F Overheat X Defect J Jam G Fire B Batt", "F1-F8 Demo (F9 stop)  T Report  M Service  N Night", "WASD worker  K Sound  V 3D  P Shot  1-4 Camera"};
    for (int i = 0; i < 4; i++) text(PX, 58 - i * 12, hp[i], GLUT_BITMAP_HELVETICA_10);
    C(.6f, .7f, .85f); text(PX, 6, fmt("Coll:%d  Curtain:%d  Fire:%d  Jam:%d   t=%ds", nCollisions, nCurtain, nFire, nJams, (int)simTime), GLUT_BITMAP_HELVETICA_10);
}

static void drawBanner() {
    string a; int lvl = 0;
    if (fireAlarm) { a = fireOut ? "FIRE EXTINGUISHED - press R to reset" : (sprinklers ? "FIRE ALARM - SPRINKLERS ACTIVE" : "FIRE ALARM - SMOKE DETECTED"); lvl = 2; }
    else if (estop) { a = collisionFlash > 0 ? "COLLISION DETECTED - AUTO EMERGENCY STOP (press R)" : "EMERGENCY STOP ACTIVE - press R to restart"; lvl = 2; }
    else if (anyStop()) { for (int i = 0; i < 4; i++) if (M[i].st == 2) a = string("OVERHEAT SHUTDOWN: ") + M[i].name; lvl = 2; }
    else if (safetyPause) { a = (curtainTrip && !workerInside) ? "LIGHT CURTAIN TRIPPED - press R to reset" : "LIGHT CURTAIN BROKEN - ROBOT CELL HALTED"; lvl = 2; }
    else if (jamAlert) { a = "CONVEYOR 2 JAM - press R to clear"; lvl = 1; }
    else if (fkYield) { a = "FORKLIFT YIELDING - WORKER AHEAD"; lvl = 1; }
    else if (anyWarn()) { for (int i = 0; i < 4; i++) if (M[i].st == 1) a = string("TEMPERATURE WARNING: ") + M[i].name; lvl = 1; }
    else if (proximity) { a = "PROXIMITY ALERT - approaching robot cell"; lvl = 1; }
    else if (!simRun) { a = "PRODUCTION PAUSED"; lvl = 1; }
    if (a.empty()) return;
    float al = blinkOn(2.5f) ? .88f : .55f;
    if (lvl == 2) C(.8f, .05f, .05f, al); else C(.85f, .55f, 0, al);
    float w = tw(a, GLUT_BITMAP_HELVETICA_18) + 40;
    rect(490 - w / 2, 650 - 4, w, 30); C(1, 1, 1); textC(490, 652 + 4, a, GLUT_BITMAP_HELVETICA_18);
}

static void drawScenarioCaption() {
    if (scenId < 0) return;
    Scen& sc = scenarios[scenId]; float dur = sc.steps.back().t, w = 700, x0 = 490 - w / 2;
    C(0, 0, 0, .68f); rect(x0, 12, w, 46); C(.3f, .6f, 1, .95f); rect(x0, 12, 4, 46);
    C(.55f, .8f, 1); text(x0 + 14, 42, fmt("DEMO %d/%d   %s", scenId + 1, (int)scenarios.size(), sc.name), GLUT_BITMAP_HELVETICA_12);
    C(1, 1, 1); text(x0 + 14, 22, scenText, GLUT_BITMAP_HELVETICA_12);
    C(.3f, .7f, 1); rect(x0, 10, w * clampf(scenClock / dur, 0, 1), 3);
}

// ------------------------------ GLUT callbacks -----------------------
static void saveShot() {
    int w = winW, h = winH, pad = (4 - (w * 3) % 4) % 4; vector<unsigned char> px((size_t)w * h * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, px.data());
    char name[64]; snprintf(name, sizeof name, "screenshot_%03d.bmp", ++shotNo);
    FILE* f = fopen(name, "wb"); if (!f) { addLog("Screenshot failed", 1); return; }
    unsigned int fsz = 54 + (w * 3 + pad) * h, off = 54, dib = 40, sz = (w * 3 + pad) * h, ppm = 2835, zero = 0; unsigned short pl = 1, bpp = 24;
    int ww = w, hh = h; fwrite("BM", 1, 2, f); fwrite(&fsz, 4, 1, f); fwrite(&zero, 4, 1, f); fwrite(&off, 4, 1, f);
    fwrite(&dib, 4, 1, f); fwrite(&ww, 4, 1, f); fwrite(&hh, 4, 1, f); fwrite(&pl, 2, 1, f); fwrite(&bpp, 2, 1, f);
    fwrite(&zero, 4, 1, f); fwrite(&sz, 4, 1, f); fwrite(&ppm, 4, 1, f); fwrite(&ppm, 4, 1, f); fwrite(&zero, 4, 1, f); fwrite(&zero, 4, 1, f);
    unsigned char padb[4] = {0, 0, 0, 0};
    for (int y = 0; y < h; y++) { for (int x = 0; x < w; x++) { unsigned char* q = &px[((size_t)y * w + x) * 3]; unsigned char bgr[3] = {q[2], q[1], q[0]}; fwrite(bgr, 1, 3, f); } fwrite(padb, 1, pad, f); }
    fclose(f); addLog(string("Screenshot saved: ") + name, 0);
}
static void display() {
    glClearColor(.03f, .03f, .05f, 1); glClear(GL_COLOR_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glEnable(GL_SCISSOR_TEST); glScissor((int)vpX, (int)vpY, (int)(FACT_W * vpS), (int)(WIN_H * vpS));
    if (mode3d) {
        glViewport((int)vpX, (int)vpY, (int)(FACT_W * vpS), (int)(WIN_H * vpS));
        glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
        float t = 50.f * tanf(20.f * PI / 180.f), r = t * FACT_W / (float)WIN_H; glFrustum(-r, r, -t, t, 50.0, 8000.0);
        glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
        glTranslatef(0, 0, -1000.f / camZ); glRotatef(pitch, 1, 0, 0); glRotatef(yaw, 0, 1, 0); glTranslatef(-camX, -camY, 0);
        drawScene();
        glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW);
        glViewport((int)vpX, (int)vpY, (int)(WIN_W * vpS), (int)(WIN_H * vpS));
    } else {
        glPushMatrix(); glTranslatef(490, 360, 0); glScalef(camZ, camZ, 1); glTranslatef(-camX, -camY, 0);
        drawScene(); glPopMatrix();
    }
    drawBanner(); drawScenarioCaption();
    glDisable(GL_SCISSOR_TEST);
    drawDashboard();
    if (wantShot) { wantShot = false; saveShot(); }
    glutSwapBuffers();
}
static void reshape(int w, int h) {
    winW = w; winH = max(h, 1); float s = min(w / (float)WIN_W, winH / (float)WIN_H);
    vpS = s; vpX = (w - WIN_W * s) / 2; vpY = (winH - WIN_H * s) / 2;
    glViewport((int)vpX, (int)vpY, (int)(WIN_W * s), (int)(WIN_H * s));
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0, WIN_W, 0, WIN_H, -1, 1); glMatrixMode(GL_MODELVIEW);
}
static int lastMs = 0;
static void timer(int) {
    int now = glutGet(GLUT_ELAPSED_TIME); float dt = (now - lastMs) / 1000.f; lastMs = now;
    update(clampf(dt, 0.f, 0.05f)); glutPostRedisplay(); glutTimerFunc(16, timer, 0);
}
static void setCam(float x, float y, float z) { camTX = x; camTY = y; camTZ = z; }
static void keyDown(unsigned char k, int, int) {
    if (k >= 'A' && k <= 'Z') k = k - 'A' + 'a';
    keyState[k] = true;
    switch (k) {
    case 27: exit(0);
    case ' ': toggleRun(); break;
    case 'e': doEstop(); break;
    case 'r': restartSystem(); break;
    case '+': case '=': speedF = min(3.f, speedF + .25f); break;
    case '-': case '_': speedF = max(.25f, speedF - .25f); break;
    case 'f': faultM = faultNext; faultNext = (faultNext + 1) % 4; faultTimer = 8.f; addLog(string("FAULT injected: ") + M[faultM].name + " cooling failure", 1); break;
    case 'x': nextDefect = true; addLog("Next product will be defective", 0); break;
    case 'm': for (int i = 0; i < 4; i++) { M[i].maint = false; M[i].runtime = 0; } addLog("Maintenance performed on all machines", 0); break;
    case 'n': nightMode = !nightMode; break;
    case 'v': mode3d = !mode3d; addLog(mode3d ? "3D view ON - drag mouse to rotate" : "2D view", 0); break;
    case 'p': wantShot = true; break;
    case 'j': injectJam(); break;
    case 9: dashTab = (dashTab + 1) % 3; break;
    case 'g': igniteFire(); break;
    case 'b': fkBat = 15.f; addLog("TEST: forklift battery set to 15%", 1); break;
    case 't': writeReport(); addLog("Report saved: factory_report.txt", 0); break;
    case 'k': soundOn = !soundOn; addLog(soundOn ? "Sound ON" : "Sound OFF", 0); break;
    case '0': resetAll(); break;
    case '1': setCam(490, 360, 1.f); break;
    case '2': setCam(450, 480, 1.9f); break;
    case '3': setCam(230, 230, 1.9f); break;
    case '4': setCam(810, 300, 1.9f); break;
    }
}
static void keyUp(unsigned char k, int, int) { if (k >= 'A' && k <= 'Z') k = k - 'A' + 'a'; keyState[k] = false; }
static void specialDown(int k, int, int) { if (k >= GLUT_KEY_F1 && k <= GLUT_KEY_F8) startScenario(k - GLUT_KEY_F1); if (k == GLUT_KEY_F9) stopScenario(false); if (k == GLUT_KEY_LEFT) arrowK[0] = true; if (k == GLUT_KEY_RIGHT) arrowK[1] = true; if (k == GLUT_KEY_UP) arrowK[2] = true; if (k == GLUT_KEY_DOWN) arrowK[3] = true; }
static void specialUp(int k, int, int) { if (k == GLUT_KEY_LEFT) arrowK[0] = false; if (k == GLUT_KEY_RIGHT) arrowK[1] = false; if (k == GLUT_KEY_UP) arrowK[2] = false; if (k == GLUT_KEY_DOWN) arrowK[3] = false; }
static void mouse(int b, int s, int x, int y) {
    float lx = (x - vpX) / vpS, ly = (winH - y - vpY) / vpS;
    if (s != GLUT_DOWN) { dragging = false; return; }
    if (b == 3) { camTZ = min(4.f, camTZ * 1.12f); return; }
    if (b == 4) { camTZ = max(.7f, camTZ / 1.12f); return; }
    if (b == GLUT_LEFT_BUTTON && lx >= FACT_W) {
        for (int i = 0; i < 3; i++) if (hit(tabs[i], lx, ly)) { dashTab = i; return; }
        if (dashTab == 2) {
            for (int i = 0; i < (int)scenarios.size(); i++) if (hit(scBtn(i), lx, ly)) { startScenario(i); return; }
            if (scenId >= 0 && hit(scStop, lx, ly)) { stopScenario(false); return; }
        }
    }
    if (b == GLUT_LEFT_BUTTON)
        for (int i = 0; i < 3; i++) if (lx >= btns[i].x && lx <= btns[i].x + btns[i].w && ly >= btns[i].y && ly <= btns[i].y + btns[i].h) {
            if (i == 0) toggleRun(); else if (i == 1) doEstop(); else restartSystem(); return;
        }
    if (lx < FACT_W) { dragging = true; dragBtn = b; lastMX = x; lastMY = y; }
}
static void motion(int x, int y) {
    if (!dragging) return;
    int dx = x - lastMX, dy = y - lastMY; lastMX = x; lastMY = y;
    if (mode3d && dragBtn == GLUT_LEFT_BUTTON) { yaw = clampf(yaw + dx * .4f, -65.f, 65.f); pitch = clampf(pitch + dy * .3f, -5.f, 60.f); }
    else { float k = 1.f / (vpS * camZ); camTX = clampf(camTX - dx * k, 0, FACT_W); camTY = clampf(camTY + dy * k, 0, 720); camX = camTX; camY = camTY; }
}

int main(int argc, char** argv) {
    srand((unsigned)time(NULL));
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WIN_W, WIN_H);
    glutCreateWindow("Intelligent Industrial Factory Safety & Automation Simulator - IIUC");
    logFileOpen(); atexit(atExitReport); initTextures(); audioInit();
    glEnable(GL_BLEND); normBlend(); glEnable(GL_LINE_SMOOTH); glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    resetMachines(); initArm(); initScenarios();
    addLog("Simulator started - factory running", 0); addLog("Events are saved in factory_log.txt", 0);
    glutDisplayFunc(display); glutReshapeFunc(reshape);
    glutKeyboardFunc(keyDown); glutKeyboardUpFunc(keyUp); glutSpecialFunc(specialDown); glutSpecialUpFunc(specialUp);
    glutMouseFunc(mouse); glutMotionFunc(motion); glutIgnoreKeyRepeat(1);
    lastMs = glutGet(GLUT_ELAPSED_TIME); glutTimerFunc(16, timer, 0);
    glutMainLoop();
    return 0;
}
