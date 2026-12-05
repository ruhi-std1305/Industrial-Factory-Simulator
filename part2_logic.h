// ------------------------------ actions ------------------------------
static void resetAll() {
    prods.clear(); parts.clear(); cargo.clear(); rackItems.clear();
    nProduced = nScanned = nAccepted = nRejected = nDelivered = nCollisions = 0;
    binCnt[0] = binCnt[1] = binCnt[2] = binCnt[3] = 0; nType[0] = nType[1] = nType[2] = 0; jamAlert = false;
    aiX = 760; aiY = 65; aiTX = 760; aiTY = 65; aiWait = 1; aiPhase = 0; aiMoving = false; scanTimes.clear(); powerHist.clear();
    spawnT = 0; faultTimer = 0; simRun = true; estop = false; safetyPause = false; collisionFlash = 0; colCool = 0;
    resetMachines(); initArm();
    fx = WH_X; fdir = -1; fst = F_IDLE; forkH = forkTgt = 0; fLoaded = fUnloaded = false; fTimer = 0; fkYield = false;
    fkBat = 100.f; fkDead = false; fkSwapT = 0; curtainTrip = false; fireAlarm = false; sprinklers = false; fireOut = false; fireM = -1; fireInt = 0; workerInside = prevInside = false;
    fireNext = 0; sprinkT = 0; smokeDen = 0; fireAcc = 0; waterAcc = 0;
    for (int i = 0; i < 4; i++) { emitAcc[i] = 0; gateOpen[i] = 0; }
    nextDefect = false; feederBlocked = false; rackClear = 0; scanFlash = 0; scanWt = 0; scanBad = false; jamSince = 0;
    armT = 0;
    nCurtain = nFire = nJams = nEstops = nOverheat = nCharges = 0; peakPower = 0;
    tTotal = tRun = idealUnits = bucketT = 0; lastAcc = lastRej = 0; chartB.clear(); wAuto = false;
    wx = 235; wy = 68; safeSince = simTime;
    addLog("System fully reset", 0);
}
static void toggleRun() { simRun = !simRun; addLog(simRun ? "Production resumed" : "Production paused", 0); }
static void doEstop() {
    if (!estop) { estop = true; nEstops++; safeSince = simTime; addLog("EMERGENCY STOP - all machinery halted", 2); burst(450, 300, 22, 22); burst(SX, SY + 25, 0, 14); sfx(S_CLANK); }
}
static void restartSystem() {
    if (fireAlarm) {
        if (!fireOut) { addLog("Cannot reset: fire alarm still active", 1); return; }
        fireAlarm = false; fireOut = false; sprinklers = false; addLog("Fire alarm reset", 0);
    }
    if (curtainTrip) {
        if (workerInside) addLog("Cannot reset light curtain: worker still inside the cell", 1);
        else { curtainTrip = false; addLog("Light curtain reset - cell ready", 0); }
    }
    bool wasE = estop; estop = false; simRun = true; collisionFlash = 0; faultTimer = 0;
    if (wasE) addLog("E-stop released - system restarted", 0);
    size_t n0 = prods.size();
    prods.erase(remove_if(prods.begin(), prods.end(), [](const Product& p) { return p.jam; }), prods.end());
    if (prods.size() != n0) addLog("Jammed product removed - belt clear", 0);
    jamAlert = false;
}

// ------------------------------ simulation ---------------------------
static bool matchDest(int d, const Product& p) {
    if (d == 0) return p.defect; return !p.defect && (3 - p.type) == d;
}
static bool beltClearAtPlace() {
    for (auto& p : prods) if (p.st == P_C2 && fabsf(p.x - PLACE_X) < PROD_SIZE + 12) return false; return true;
}
static void startSeg(int step) {
    armStep = step; armT = 0; armF1 = ar1; armF2 = ar2;
    float d = max(fabsf(WA1[step] - ar1), fabsf(WA2[step] - ar2));
    armDur = max(0.22f, d / 4.5f);
}
static void updateArm(float dt) {
    bool act = active(1);
    if (act) grip = clampf(grip + (gripTgt ? 1.f : -1.f) * dt * 5.f, 0.f, 1.f);
    if (act) {
        float sdt = dt * speedF;
        if (armPause > 0) armPause -= sdt;
        else if (armArrived) {
            armArrived = false;
            if (armStep == 6) armStep = -1; else startSeg(armStep + 1);
        } else if (armStep < 0) {
            for (auto& p : prods) if (p.st == P_WAIT) { startSeg(0); break; }
        } else if (!(armStep == 4 && armT == 0 && !beltClearAtPlace())) {
            armT += sdt / armDur;
            if (armT >= 1.f) {
                armT = 1.f; ar1 = WA1[armStep]; ar2 = WA2[armStep]; armArrived = true;
                if (armStep == 1) {
                    Product* best = nullptr;
                    for (auto& p : prods) if (p.st == P_WAIT && (!best || fabsf(p.x - PICK_X) < fabsf(best->x - PICK_X))) best = &p;
                    if (best) { best->st = P_GRIP; gripTgt = true; sfx(S_CLANK); burst(best->x, best->y + PROD_SIZE / 2, 0, 5); }
                    armPause = 0.35f;
                } else if (armStep == 4) {
                    gripTgt = false;
                    for (auto& p : prods) if (p.st == P_GRIP) { p.st = P_C2; p.x = PLACE_X; p.y = PROD_Y; p.scanned = false; sfx(S_CLANK); burst(PLACE_X, PROD_Y + PROD_SIZE / 2, 0, 4); }
                    armPause = 0.3f;
                }
            } else {
                float s = armT * armT * (3 - 2 * armT);
                ar1 = armF1 + (WA1[armStep] - armF1) * s; ar2 = armF2 + (WA2[armStep] - armF2) * s;
            }
        }
    }
    float ex, ey, ax, ay; fk(ar1, ar2, ex, ey, ax, ay);
    for (auto& p : prods) if (p.st == P_GRIP) { p.x = ex; p.y = ey - 42; }
}

static void updateProducts(float dt) {
    bool c1 = active(0), c2 = active(2);
    float v = 70.f * speedF;
    for (auto& p : prods) {
        if (p.st == P_DROP) {
            p.vy += 900 * dt; p.y -= p.vy * dt;
            if (p.y <= PROD_Y) { p.y = PROD_Y; p.vy = 0; p.st = P_C1; }
        } else if (p.st == P_C1 && c1) {
            float nx = p.x + v * dt, lim = PICK_X;
            for (auto& q : prods) {
                if (&q == &p) continue;
                bool obst = q.st == P_C1 || q.st == P_WAIT || (q.st == P_GRIP && q.y < PROD_Y + PROD_SIZE + 6);
                if (obst && q.x > p.x) lim = min(lim, q.x - PROD_SIZE - 8);
            }
            p.x = max(p.x, min(nx, lim));
            if (p.x >= PICK_X - 0.5f) { p.x = PICK_X; p.st = P_WAIT; }
        } else if (p.st == P_C2 && c2 && !p.jam) {
            float nx = p.x + v * dt, lim = 1e9f;
            for (auto& q : prods) if (&q != &p && q.st == P_C2 && q.x > p.x) lim = min(lim, q.x - PROD_SIZE - 8);
            p.x = max(p.x, min(nx, lim));
            if (!p.scanned && p.x >= SCAN_X) {
                p.scanned = true; nScanned++; scanTimes.push_back(simTime); scanFlash = 1.4f; scanBad = p.defect; scanWt = p.wt; sfx(S_BEEP);
                if (p.defect) { addLog(fmt("Inspection: DEFECT (%.1f kg) - rejecting", p.wt), 1); sfx(S_BUZZ); }
            }
            int d = -1;
            if (p.scanned) {
                if (p.defect && p.x >= GATE_X[0]) d = 0;
                else if (!p.defect && p.x >= GATE_X[3 - p.type]) d = 3 - p.type;
            }
            if (d >= 0) { p.st = P_FALL; p.dest = d; p.vy = 0; p.x = GATE_X[d]; }
        } else if (p.st == P_C3 && c2) {
            float nx = p.x - v * dt, lim = -1e9f;
            for (auto& q : prods) if (&q != &p && q.st == P_C3 && q.x < p.x) lim = max(lim, q.x + PROD_SIZE + 8);
            p.x = min(p.x, max(nx, lim));
            if (p.x <= BIN_CX[0] + 0.5f) { p.x = BIN_CX[0]; p.st = P_FALL; p.vy = 0; }
        } else if (p.st == P_FALL) {
            p.vy += 1000 * dt; p.y -= p.vy * dt;
            if (p.dest == 0 && p.stage == 0 && p.y <= C3_TOP + PROD_SIZE / 2) {
                p.y = C3_TOP + PROD_SIZE / 2; p.vy = 0; p.st = P_C3; p.stage = 1; sfx(S_THUD);
            } else if (p.y <= FLOOR_Y + 22) {
                p.st = P_DONE; binCnt[p.dest]++; sfx(S_THUD);
                if (p.dest == 0) nRejected++; else { nAccepted++; nType[3 - p.dest]++; }
            }
        }
    }
    prods.erase(remove_if(prods.begin(), prods.end(), [](const Product& p) { return p.st == P_DONE; }), prods.end());
    if (binCnt[0] >= 16) { binCnt[0] = 0; addLog("Reject bin emptied by crew", 0); }
    for (int d = 0; d < 4; d++) {
        bool want = false;
        for (auto& p : prods) {
            if (p.st == P_C2 && p.scanned && matchDest(d, p) && p.x > GATE_X[d] - 55) want = true;
            if (p.st == P_FALL && p.dest == d && p.y > BELT_TOP - 80) want = true;
        }
        gateOpen[d] += ((want ? 1.f : 0.f) - gateOpen[d]) * min(1.f, dt * 10.f);
    }
}

static void updateSpawn(float dt) {
    if (!active(0)) return;
    spawnT += dt * speedF;
    if (spawnT >= 3.4f) {
        bool clear = true;
        for (auto& p : prods) if (p.st == P_DROP || (p.st == P_C1 && p.x < C1_X0 + PROD_SIZE + 16)) clear = false;
        if (clear) {
            Product p; p.x = 105; p.y = 515; p.vy = 0; p.type = rand() % 3;
            p.defect = nextDefect || (rand() % 100 < 14); nextDefect = false;
            p.scanned = false; p.st = P_DROP; p.dest = 0; p.stage = 0; p.jam = false;
            p.wt = p.defect ? (rand() % 2 ? 2.0f + (rand() % 12) / 10.f : 7.8f + (rand() % 12) / 10.f) : 4.5f + (rand() % 21) / 10.f; prods.push_back(p); nProduced++; spawnT = 0; feederBlocked = false;
        } else if (!feederBlocked) { feederBlocked = true; addLog("Feeder blocked - belt congestion", 1); }
    }
}

static void fkBox(float& lo, float& hi) { float a = fx - fdir * 50, b = fx + fdir * 105; lo = min(a, b); hi = max(a, b); }
static bool aheadOf(float px, float py, int dir) {
    float lo, hi; fkBox(lo, hi); if (dir > 0) hi += 95; else lo -= 95;
    return px >= lo && px <= hi && py < 50;
}
static bool workerAhead(int dir) { return aheadOf(wx, wy, dir) || aheadOf(aiX, aiY, dir); }

static void updateForklift(float dt) {
    forkH += (forkTgt - forkH) * min(1.f, dt * 3.5f);
    bool wasYield = fkYield; fkYield = false;
    if (!active(3)) return;
    float sdt = dt * speedF;
    if (fkBat <= 0.f) {   // battery empty -> battery swap
        fkBat = 0.f; if (!fkDead) { fkDead = true; fkSwapT = 6.f; addLog("Forklift battery EMPTY - swapping battery", 2); }
    }
    if (fkDead) { fkSwapT -= dt; if (fkSwapT <= 0) { fkDead = false; fkBat = 50.f; addLog("Forklift battery swapped", 0); } return; }
    switch (fst) {
    case F_IDLE:
        if (fkBat < 25.f) { fst = F_TO_CHG; addLog("Forklift battery low - going to charger", 1); }
        else if (binCnt[1] + binCnt[2] + binCnt[3] >= 3) fst = F_TO_DOCK;
        break;
    case F_CHARGE:
        fkBat = min(100.f, fkBat + 9.f * dt);
        if (fkBat >= 95.f) { fst = F_IDLE; addLog("Forklift fully charged", 0); }
        break;
    case F_TO_DOCK: case F_TO_WH: case F_TO_CHG: {
        float target = (fst == F_TO_DOCK) ? DOCK_X : (fst == F_TO_CHG ? CHG_X : WH_X);
        int dir = target > fx ? 1 : -1; fdir = dir;
        if (workerAhead(dir)) { if (!wasYield) sfx(S_HORN); fkYield = true; break; }
        float step = 110.f * sdt;
        fWheel += dir * step * 0.12f;
        if (fabsf(target - fx) <= step) {
            fx = target;
            if (fst == F_TO_DOCK) { fst = F_LOAD; fTimer = 0; fLoaded = false; forkTgt = 0; }
            else if (fst == F_TO_CHG) { fst = F_CHARGE; fdir = -1; forkTgt = 0; nCharges++; addLog("Forklift connected to charger", 0); }
            else {
                fst = F_UNLOAD; fTimer = 0; fUnloaded = false;
                int lv = ((int)rackItems.size() / 6) % 3; forkTgt = (140.f + lv * 50.f + 4.f - 30.f) / 220.f;
            }
        } else fx += dir * step;
        break; }
    case F_LOAD:
        fTimer += sdt;
        if (!fLoaded && fTimer > 0.8f) {
            fLoaded = true; sfx(S_CLANK); int n = min(6, binCnt[1] + binCnt[2] + binCnt[3]);
            for (int i = 0; i < n; i++) for (int d = 3; d >= 1; d--) if (binCnt[d] > 0) { binCnt[d]--; cargo.push_back(3 - d); break; }
            forkTgt = 0.08f;
        }
        if (fTimer > 1.7f) fst = F_TO_WH;
        break;
    case F_UNLOAD:
        fTimer += sdt;
        if (!fUnloaded && fTimer > 1.5f) {
            fUnloaded = true; sfx(S_CLANK); nDelivered += (int)cargo.size();
            for (int t : cargo) rackItems.push_back(t);
            addLog(fmt("Forklift stored %d items in warehouse", (int)cargo.size()), 0);
            cargo.clear(); forkTgt = 0;
            if (rackItems.size() >= 18) { rackClear = 2.5f; addLog("Warehouse full - truck dispatched", 0); }
        }
        if (fTimer > 2.7f) fst = F_IDLE;
        break;
    }
    if (!fkYield) {   // battery drain (not while waiting for a worker)
        if (fst == F_TO_DOCK || fst == F_TO_WH || fst == F_TO_CHG) fkBat -= 0.8f * sdt;
        else if (fst == F_LOAD || fst == F_UNLOAD) fkBat -= 0.4f * sdt;
        else if (fst == F_IDLE) fkBat -= 0.02f * sdt;
    }
}

static void updateSafety(float dt) {
    colCool -= dt; if (collisionFlash > 0) collisionFlash -= dt;
    bool inside = wx >= ZX0 && wx <= ZX1 && wy >= ZY0 && wy <= ZY1;
    float ddx = wx < ZX0 ? ZX0 - wx : (wx > ZX1 ? wx - ZX1 : 0), ddy = wy < ZY0 ? ZY0 - wy : (wy > ZY1 ? wy - ZY1 : 0);
    proximity = !inside && sqrtf(ddx * ddx + ddy * ddy) < 45.f;
    workerInside = inside;
    if (inside && !prevInside) { curtainTrip = true; nCurtain++; addLog("LIGHT CURTAIN BROKEN - robot cell stopped", 2); sfx(S_BUZZ); }
    if (!inside && prevInside && curtainTrip) addLog("Worker left the cell - press R to reset light curtain", 1);
    prevInside = inside;
    safetyPause = inside || curtainTrip;
    float lo, hi; fkBox(lo, hi);
    // a collision needs a forklift that is really driving (not stopped, paused or swapping its battery)
    if (fkMoving() && active(3) && wx >= lo - 6 && wx <= hi + 6 && wy < 46 && colCool <= 0) {
        nCollisions++; colCool = 3.f; collisionFlash = 4.f; estop = true; safeSince = simTime;
        addLog("COLLISION worker/forklift - AUTO E-STOP", 2); sfx(S_CRASH); burst(fx + fdir * 85, fkBaseY() + 30, 82, 30);
    }
    if (rackClear > 0) { rackClear -= dt; if (rackClear <= 0) rackItems.clear(); }
}

static void updateWorker(float dt) {
    if (wAuto) {      // demo scenario walks the worker automatically
        float dx = wTX - wx, dy = wTY - wy, d = sqrtf(dx * dx + dy * dy);
        wMoving = d > 3.f;
        if (wMoving) { float st = min(d, 120.f * dt); wx += dx / d * st; wy += dy / d * st; if (fabsf(dx) > 1) wFace = dx > 0 ? 1 : -1; wPhase += dt * 10; }
        return;
    }
    float mx = 0, my = 0;
    if (keyState['a'] || arrowK[0]) mx -= 1;
    if (keyState['d'] || arrowK[1]) mx += 1;
    if (keyState['w'] || arrowK[2]) my += 1;
    if (keyState['s'] || arrowK[3]) my -= 1;
    wx = clampf(wx + mx * 135 * dt, 25, 955); wy = clampf(wy + my * 80 * dt, 6, 86);
    if (mx != 0) wFace = mx > 0 ? 1 : -1;
    wMoving = (mx != 0 || my != 0); if (wMoving) wPhase += dt * 10;
}

static void updateAI(float dt) {
    if (aiWait > 0) { aiWait -= dt; aiMoving = false; return; }
    if (fkMoving() && !fkYield && aiY < 52 && fabsf(aiX - fx) < 150) { aiMoving = false; return; }   // lets the forklift pass
    float dx = aiTX - aiX, dy = aiTY - aiY, d = sqrtf(dx * dx + dy * dy);
    if (d < 4.f) { aiWait = 2.f + (rand() % 30) / 10.f; aiTX = 560.f + rand() % 380; aiTY = 10.f + rand() % 72; aiMoving = false; return; }
    float st = 70.f * dt; aiX += dx / d * st; aiY += dy / d * st * .7f;
    if (fabsf(dx) > 1) aiFace = dx > 0 ? 1 : -1;
    aiPhase += dt * 8; aiMoving = true;
}

static void updateThermal(float dt) {
    float tdt = dt * 3.f;
    bool mv = fkMoving();
    float load[4] = {active(0) ? 1.f : 0.f, (active(1) && armStep >= 0) ? 1.f : 0.f, active(2) ? 1.f : 0.f, (active(3) && mv) ? 1.f : 0.f};
    for (int i = 0; i < 4; i++) {
        Machine& m = M[i]; m.load = load[i];
        float heat = active(i) ? m.heatBase * speedF * (0.25f + 0.75f * load[i]) : 0.f;
        if (m.maint) heat *= 1.25f;
        if (faultTimer > 0 && faultM == i && simRun) heat += 4.f;
        if (i < 3 && fireM == i) heat += 8.f * fireInt;
        float k = (m.st == 2) ? 0.12f : 0.05f;
        if (sprinklers && i < 3 && fabsf(FIRE_X[i] - sprinkX) < 250.f) k += 0.35f;     // sprinklers cool the machine
        m.temp = max(25.f, m.temp + (heat - k * (m.temp - 25.f)) * tdt);
        if (m.st == 0 && m.temp >= WARN_T) { m.st = 1; addLog(fmt("WARNING: %s overheating", m.name), 1); }
        else if (m.st == 1 && m.temp < WARN_T - 8) m.st = 0;
        if (m.st < 2 && m.temp >= STOP_T) { m.st = 2; nOverheat++; addLog(fmt("%s SHUT DOWN (overheat)", m.name), 2); }
        else if (m.st == 2 && m.temp < REC_T) { m.st = 0; addLog(fmt("%s cooled down - restarted", m.name), 0); }
        if (active(i) && load[i] > 0) m.runtime += dt;
        if (!m.maint && m.runtime >= 120.f) { m.maint = true; addLog(fmt("Maintenance due: %s", m.name), 1); }
        // predictive maintenance: where is the temperature heading?
        if (heat <= 0.f) m.heatAvg = 0.f; else m.heatAvg += (heat - m.heatAvg) * min(1.f, dt / 3.f);
        float teq = 25.f + m.heatAvg / k; m.eta = -1.f;
        if (m.st < 2 && teq > STOP_T + 1.f && m.temp < STOP_T) m.eta = -logf((teq - STOP_T) / (teq - m.temp)) / (3.f * k);
        if (m.eta >= 0 && m.eta < 30.f && !m.predAlert) { m.predAlert = true; addLog(fmt("PREDICT: %s may shut down in ~%d s", m.name, (int)m.eta + 1), 1); }
        if (m.eta < 0 || m.eta > 45.f) m.predAlert = false;
    }
    if (faultTimer > 0) faultTimer -= dt;
}

static void updatePower(float dt) {
    float tot = 1.2f + (nightMode ? 1.0f : 0.f) + (fst == F_CHARGE ? 4.f : 0.f) + (sprinklers ? 1.5f : 0.f);
    for (int i = 0; i < 4; i++) {
        float a = (simRun && !estop && M[i].st != 2) ? (0.12f + 0.88f * M[i].load * powf(speedF, 0.8f)) : 0.04f;
        M[i].power = M[i].powerBase * a; tot += M[i].power;
    }
    totalPower += (tot - totalPower) * min(1.f, dt * 3.f); peakPower = max(peakPower, totalPower);
    histT += dt; if (histT >= 0.3f) { histT = 0; powerHist.push_back(totalPower); if (powerHist.size() > 100) powerHist.pop_front(); }
}

static void updateParticles(float dt) {
    float px[4] = {240, 450, 700, fx}, py[4] = {380, 448, 380, fkBaseY() + 95}, pz[4] = {22, 0, 22, 82};
    for (int i = 0; i < 4; i++) {
        if (M[i].st >= 1) {
            emitAcc[i] += dt * (M[i].st == 2 ? 40.f : 22.f);
            while (emitAcc[i] >= 1.f) {
                emitAcc[i] -= 1.f; Part p; p.x = px[i] + (rand() % 30 - 15); p.y = py[i]; p.z = pz[i]; p.vx = (float)(rand() % 16 - 8); p.vy = 30.f + rand() % 30;
                p.kind = (M[i].st == 2) ? 0 : 2; if (p.kind == 2) p.vy += 20;
                p.maxlife = p.life = 1.5f + (rand() % 10) / 10.f; p.sz = 5.f + rand() % 5; parts.push_back(p);
            }
            if (M[i].st == 2 && rand() % 100 < 3) burst(px[i], py[i] - 10, pz[i], 8);   // electrical sparks
        }
    }
    if (fireM >= 0 && fireInt > 0) {      // flames + thick smoke
        fireAcc += dt * 70.f * fireInt;
        while (fireAcc >= 1.f) {
            fireAcc -= 1.f; Part p; p.x = FIRE_X[fireM] + (rand() % 29 - 14); p.y = FIRE_Y[fireM]; p.z = pz[fireM]; p.vx = (float)(rand() % 21 - 10); p.vy = 60.f + rand() % 60;
            p.kind = 4; p.maxlife = p.life = .6f + (rand() % 40) / 100.f; p.sz = 6.f + rand() % 6; parts.push_back(p);
            Part q = p; q.kind = 5; q.vy = 40.f + rand() % 30; q.maxlife = q.life = 1.8f + (rand() % 8) / 10.f; q.sz = 8.f; parts.push_back(q);   // fire smoke (what the detector senses)
        }
    }
    if (sprinklers) {                      // water from the ceiling nozzles
        waterAcc += dt * 30.f;
        while (waterAcc >= 1.f) {
            waterAcc -= 1.f;
            for (float nx = 120; nx < FACT_W; nx += 150) if (fabsf(nx - sprinkX) < 230.f) {
                Part p; p.x = nx + (rand() % 13 - 6); p.y = 536; p.z = (float)(rand() % 50 - 10); p.vx = (float)(rand() % 51 - 25); p.vy = -(200.f + rand() % 100);
                p.kind = 3; p.maxlife = p.life = 1.6f; p.sz = 1.f; parts.push_back(p);
            }
        }
    }
    for (auto& p : parts) {
        p.x += p.vx * dt; p.y += p.vy * dt; p.life -= dt;
        if (p.kind == 1) p.vy -= 600.f * dt;
        else if (p.kind == 3) { p.vy -= 350.f * dt; if (p.y < FLOOR_Y + 3) p.life = 0; }
        else if (p.kind == 4) p.sz = max(1.f, p.sz - dt * 11.f);
        else p.sz += dt * 9;
    }
    parts.erase(remove_if(parts.begin(), parts.end(), [](const Part& p) { return p.life <= 0; }), parts.end());
}

// ------------------------------ fire alarm ---------------------------
static void igniteFire() {
    if (fireAlarm) { addLog("Reset the fire alarm (R) before starting another fire", 1); return; }
    if (fireM >= 0) { addLog("A fire is already burning", 1); return; }
    fireM = fireNext; fireNext = (fireNext + 1) % 3; fireInt = .35f;
    addLog(fmt("FIRE started at %s!", M[fireM].name), 2);
}
static void updateFire(float dt) {
    // the smoke detector only senses fire smoke (kind 5), so overheated machines cannot set off a false fire alarm
    smokeDen = 0; for (auto& p : parts) if (p.kind == 5) smokeDen += 1.f;
    if (fireM >= 0 && !sprinklers) fireInt = min(1.f, fireInt + dt * .35f);
    if (!fireAlarm && smokeDen > 110.f) {      // smoke detector
        fireAlarm = true; fireOut = false; sprinkT = 1.5f; nFire++;
        if (fireM >= 0) sprinkX = FIRE_X[fireM]; else { int hm = 0; for (int i = 1; i < 3; i++) if (M[i].temp > M[hm].temp) hm = i; sprinkX = FIRE_X[hm]; }
        addLog("SMOKE DETECTED - FIRE ALARM! All machinery cut", 2); sfx(S_BUZZ);
    }
    if (fireAlarm) {
        if (sprinkT > 0) sprinkT -= dt;
        else if (!sprinklers && !fireOut) { sprinklers = true; addLog("Sprinklers ACTIVATED", 1); }
        if (sprinklers) {
            if (fireM >= 0) { fireInt -= dt * .22f; if (fireInt <= 0) { fireInt = 0; fireM = -1; addLog("Fire extinguished", 0); } }
            if (fireM < 0 && smokeDen < 25.f) { sprinklers = false; fireOut = true; addLog("Sprinklers OFF - press R to reset the system", 0); }
        }
    }
}

// ------------------------------ report -------------------------------
static const char* mStateStr(int i) {
    if (fireAlarm) return "FIRE ALARM"; if (estop) return "E-STOP"; if (M[i].st == 2) return "OVERHEAT"; if (M[i].st == 1) return "WARNING";
    if (i == 2 && jamAlert) return "JAMMED"; if (i == 3 && fst == F_CHARGE) return "CHARGING"; if (i < 3 && safetyPause) return "HALTED";
    if (!simRun) return "PAUSED"; return "RUNNING";
}
static void writeReport() {
    FILE* f = fopen("factory_report.txt", "w"); if (!f) return;
    time_t t = time(NULL); char tb[64]; strftime(tb, sizeof tb, "%Y-%m-%d %H:%M:%S", localtime(&t));
    int sm = (int)simTime, tot = nAccepted + nRejected;
    fprintf(f, "=====================================================\n INTELLIGENT INDUSTRIAL FACTORY - SIMULATION REPORT\n=====================================================\n");
    fprintf(f, "Generated         : %s\nSimulation time   : %02d:%02d\nSpeed setting     : x%.2f\n\n", tb, sm / 60, sm % 60, speedF);
    fprintf(f, "-- PRODUCTION --\nProduced          : %d\nAccepted          : %d\nRejected          : %d\nQuality rate      : %s\nDelivered to wh.  : %d\n",
            nProduced, nAccepted, nRejected, tot ? fmt("%.1f %%", 100.f * nAccepted / tot).c_str() : "--", nDelivered);
    fprintf(f, "Sorted Type A/B/C : %d / %d / %d\nScanned products  : %d\n\n", nType[0], nType[1], nType[2], nScanned);
    fprintf(f, "-- SAFETY EVENTS --\nCollisions        : %d\nLight curtain trips: %d\nEmergency stops   : %d\nOverheat shutdowns: %d\nConveyor jams     : %d\nFire alarms       : %d\n\n", nCollisions, nCurtain, nEstops, nOverheat, nJams, nFire);
    fprintf(f, "-- MACHINES --\n");
    for (int i = 0; i < 4; i++) fprintf(f, "%-12s temp %5.1f C   runtime %5.0f s   state %-9s %s\n", M[i].name, M[i].temp, M[i].runtime, mStateStr(i), M[i].maint ? "(service due)" : "");
    fprintf(f, "\n-- FORKLIFT --\nBattery           : %.0f %%\nCharging sessions : %d\n\n", fkBat, nCharges);
    fprintf(f, "-- POWER --\nCurrent           : %.1f kW\nPeak              : %.1f kW\n\n", totalPower, peakPower);
    fprintf(f, "-- EVENT LOG TOTALS (details in factory_log.txt) --\nInfo %d   Warnings %d   Alarms %d\n\n-- LAST EVENTS --\n", nInfoL, nWarnL, nAlarmL);
    for (auto& e : logs) fprintf(f, "  [%s] %s\n", e.lvl == 2 ? "ALARM" : (e.lvl == 1 ? "WARN" : "INFO"), e.s.c_str());
    fclose(f);
}
static void atExitReport() { writeReport(); if (logF) { fprintf(logF, "===== SESSION END =====\n"); fclose(logF); logF = NULL; } }

// ------------------------------ jam fault ----------------------------
static void injectJam() {
    Product* best = nullptr;
    for (auto& p : prods) if (p.st == P_C2 && !p.jam && (!best || p.x > best->x)) best = &p;
    if (!best) { addLog("No product on Conveyor 2 to jam yet", 1); return; }
    best->jam = true; jamSince = simTime; addLog("FAULT injected: product stuck on Conveyor 2", 1);
}
static void updateJam() {
    bool any = false; for (auto& p : prods) if (p.jam) any = true;
    if (any && !jamAlert && simTime - jamSince > 1.5f) { jamAlert = true; nJams++; addLog("JAM detected on Conveyor 2 - press R", 2); sfx(S_BUZZ); }
    if (!any) jamAlert = false;
}

// ------------------------------ sound (Windows waveOut synth) ---------
static struct { int type; float age; } sfxQ[12]; static int sfxN = 0;
static void sfx(int type) { if (!soundOn || sfxN >= 12) return; sfxQ[sfxN].type = type; sfxQ[sfxN].age = 0; sfxN++; }
#ifdef _WIN32
static const int SR = 22050, SB = 512;
typedef MMRESULT (WINAPI *PF_OPEN)(LPHWAVEOUT, UINT, LPCWAVEFORMATEX, DWORD_PTR, DWORD_PTR, DWORD);
typedef MMRESULT (WINAPI *PF_HDR)(HWAVEOUT, LPWAVEHDR, UINT);
static PF_OPEN pWaveOutOpen = NULL; static PF_HDR pWaveOutPrepare = NULL, pWaveOutWrite = NULL;
static HWAVEOUT hWave = NULL; static WAVEHDR whdr[4]; static short sbuf[4][SB];
static float humVol = 0, humPh = 0, alPh = 0, fkPh = 0, lpN = 0;
static double tg = 0;          // double + wrapped, so alarm patterns never lose precision in long sessions
static float rnd1() { return rand() / (float)RAND_MAX * 2.f - 1.f; }
static void fillBuf(int bi) {
    bool running = simRun && !estop && (active(0) || active(1) || active(2));
    float humT = running ? (0.07f + 0.03f * speedF) : 0.f;
    int alarm = (fireAlarm && fireInt > 0) ? 3 : (estop || anyStop() || collisionFlash > 0) ? 2 : ((safetyPause || anyWarn() || jamAlert || fkYield) ? 1 : 0);
    bool fkB = active(3) && !fkDead && (fst == F_TO_DOCK || fst == F_TO_WH || fst == F_TO_CHG) && !fkYield;
    for (int i = 0; i < SB; i++) {
        float s = 0;
        tg += 1.0 / SR; if (tg >= 100.0) tg -= 100.0;     // 100 s is a whole number of periods of every pattern below
        float tgf = (float)tg;
        humVol += (humT - humVol) * 0.0004f; humPh += 2 * PI * (46 + 10 * speedF) / SR; lpN += 0.03f * (rnd1() - lpN);
        s += humVol * (sinf(humPh) + .5f * sinf(2.01f * humPh) + .25f * sinf(3.03f * humPh)) + humVol * 2.2f * lpN;     // machine hum
        if (alarm == 1) { float g = fmodf(tgf * 2.5f, 1.f) < .45f ? 1.f : 0.f; alPh += 2 * PI * 880 / SR; s += g * .14f * sinf(alPh); }
        else if (alarm == 3) { float f = fmodf(tgf * 3.f, 1.f) < .5f ? 960.f : 770.f; alPh += 2 * PI * f / SR; s += .15f * sinf(alPh); }   // fire bell
        else if (alarm == 2) { float f = 650 + 350 * sinf(2 * PI * .9f * tgf); alPh += 2 * PI * f / SR; s += .16f * sinf(alPh); }  // siren
        if (fkB) { float g = fmodf(tgf * 1.6f, 1.f) < .4f ? 1.f : 0.f; fkPh += 2 * PI * 1400 / SR; s += g * .06f * sinf(fkPh); }   // reversing beep
        humPh = fmodf(humPh, 2 * PI); alPh = fmodf(alPh, 2 * PI); fkPh = fmodf(fkPh, 2 * PI);
        if (sprinklers) s += .05f * rnd1();   // sprinkler hiss
        for (int k = 0; k < sfxN; k++) {
            float a = sfxQ[k].age;
            switch (sfxQ[k].type) {
            case S_CLANK: s += rnd1() * expf(-a * 28) * .35f + sinf(2 * PI * 310 * a) * expf(-a * 22) * .25f; break;
            case S_BEEP:  if (a < .09f) s += sinf(2 * PI * 1800 * a) * .15f; break;
            case S_BUZZ:  if (a < .35f) s += (sinf(2 * PI * 170 * a) > 0 ? 1.f : -1.f) * .10f; break;
            case S_THUD:  s += sinf(2 * PI * 80 * a) * expf(-a * 16) * .4f + rnd1() * expf(-a * 40) * .1f; break;
            case S_HORN:  if (a < .5f) { float e = a < .05f ? a / .05f : 1.f; s += (sinf(2 * PI * 330 * a) + sinf(2 * PI * 415 * a)) * .08f * e; } break;
            case S_CRASH: s += rnd1() * expf(-a * 5) * .55f + sinf(2 * PI * 55 * a) * expf(-a * 6) * .45f; break;
            }
            sfxQ[k].age += 1.f / SR;
        }
        if (!soundOn) s = 0;
        sbuf[bi][i] = (short)(clampf(s, -1.f, 1.f) * 14000.f);
    }
    int w = 0; for (int k = 0; k < sfxN; k++) if (sfxQ[k].age < 1.0f) sfxQ[w++] = sfxQ[k]; sfxN = w;
}
static void audioInit() {
    WAVEFORMATEX wf; memset(&wf, 0, sizeof wf); wf.wFormatTag = WAVE_FORMAT_PCM; wf.nChannels = 1; wf.nSamplesPerSec = SR;
    wf.wBitsPerSample = 16; wf.nBlockAlign = 2; wf.nAvgBytesPerSec = SR * 2;
    HMODULE hm = LoadLibraryA("winmm.dll"); if (!hm) return;      // sound is optional: if it fails the factory just runs silently
    pWaveOutOpen = (PF_OPEN)(void*)GetProcAddress(hm, "waveOutOpen");
    pWaveOutPrepare = (PF_HDR)(void*)GetProcAddress(hm, "waveOutPrepareHeader");
    pWaveOutWrite = (PF_HDR)(void*)GetProcAddress(hm, "waveOutWrite");
    if (!pWaveOutOpen || !pWaveOutPrepare || !pWaveOutWrite) return;
    if (pWaveOutOpen(&hWave, WAVE_MAPPER, &wf, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) { hWave = NULL; return; }
    for (int i = 0; i < 4; i++) {
        memset(&whdr[i], 0, sizeof(WAVEHDR)); whdr[i].lpData = (LPSTR)sbuf[i]; whdr[i].dwBufferLength = SB * 2;
        pWaveOutPrepare(hWave, &whdr[i], sizeof(WAVEHDR)); fillBuf(i); pWaveOutWrite(hWave, &whdr[i], sizeof(WAVEHDR));
    }
}
static void audioPump() {
    if (!hWave) { sfxN = 0; return; }
    for (int i = 0; i < 4; i++) if (whdr[i].dwFlags & WHDR_DONE) { fillBuf(i); pWaveOutWrite(hWave, &whdr[i], sizeof(WAVEHDR)); }
}
#else
static void audioInit() {}
static void audioPump() { sfxN = 0; }
#endif

// ------------------------------ demo scenarios -----------------------
enum { SA_SPEED, SA_ESTOP, SA_RESTART, SA_FAULT, SA_JAM, SA_FIRE, SA_DEFECT, SA_BATT, SA_WALK, SA_CAM, SA_VIEW3D, SA_NIGHT, SA_MSG, SA_END };
struct SStep { float t; int act; float a, b, c; const char* msg; };
struct Scen { const char* name; const char* desc; vector<SStep> steps; };
static vector<Scen> scenarios;
static void initScenarios() {
    scenarios.push_back({"Normal production", "Feed, pick, scan, sort and deliver", {
        {0, SA_CAM, 490, 360, 1, "Normal production: products are fed, picked, scanned and sorted"},
        {12, SA_CAM, 450, 480, 1.9f, "The robot arm picks each product and places it on Conveyor 2"},
        {24, SA_CAM, 780, 300, 1.7f, "Products fall into bins by weight; rejects use the 3rd conveyor"},
        {36, SA_CAM, 230, 230, 1.6f, "The forklift carries finished products to the warehouse"},
        {46, SA_VIEW3D, 1, 0, 0, "3D view (drag the mouse to rotate)"},
        {46, SA_CAM, 490, 360, 1, 0},
        {58, SA_VIEW3D, 0, 0, 0, "Back to the 2D overview"},
        {62, SA_END, 0, 0, 0, 0}}});
    scenarios.push_back({"Defect detection", "Scanner weighs items, rejects bad ones", {
        {0, SA_SPEED, 1.25f, 0, 0, 0},
        {0, SA_CAM, 610, 400, 2.0f, "Defect detection: the scanner weighs every product"},
        {2, SA_DEFECT, 0, 0, 0, "A defective product (wrong weight) enters the line"},
        {9, SA_DEFECT, 0, 0, 0, "Another defective product"},
        {16, SA_DEFECT, 0, 0, 0, "And another one"},
        {24, SA_CAM, 650, 330, 1.5f, "Rejected items ride the 3rd conveyor into the reject bin"},
        {36, SA_END, 0, 0, 0, 0}}});
    scenarios.push_back({"Overheating", "Cooling failure -> warning -> shutdown", {
        {0, SA_SPEED, 2.0f, 0, 0, "Overheating: production speed raised to x2"},
        {0, SA_CAM, 490, 360, 1, 0},
        {5, SA_CAM, 450, 480, 1.9f, "Injecting a cooling failure on the Robot Arm"},
        {5, SA_FAULT, 1, 0, 0, 0},
        {14, SA_MSG, 0, 0, 0, "Warning at 70 C - automatic shutdown at 85 C"},
        {26, SA_SPEED, 1.0f, 0, 0, "The machine cooled down by itself - speed restored"},
        {34, SA_END, 0, 0, 0, 0}}});
    scenarios.push_back({"Unsafe proximity", "Worker breaks the light curtain", {
        {0, SA_CAM, 450, 300, 1.2f, "Unsafe proximity: a worker approaches the robot cell"},
        {3, SA_WALK, 440, 50, 0, "The worker crosses the light curtain"},
        {8, SA_MSG, 0, 0, 0, "Light curtain broken -> robot cell stopped immediately"},
        {10, SA_WALK, 300, 66, 0, "The worker leaves, but the cell stays locked until reset"},
        {15, SA_RESTART, 0, 0, 0, "Operator presses RESET - the cell restarts"},
        {19, SA_WALK, 235, 68, 0, 0},
        {21, SA_END, 0, 0, 0, 0}}});
    scenarios.push_back({"Emergency stop", "Operator hits E-STOP, then resets", {
        {0, SA_CAM, 490, 360, 1, "Emergency stop: normal production first"},
        {6, SA_ESTOP, 0, 0, 0, "The operator presses EMERGENCY STOP - everything halts"},
        {12, SA_RESTART, 0, 0, 0, "RESET - production resumes"},
        {18, SA_END, 0, 0, 0, 0}}});
    scenarios.push_back({"Conveyor jam", "Product stuck on Conveyor 2", {
        {0, SA_CAM, 700, 400, 1.7f, "Conveyor jam: waiting for a product on Conveyor 2"},
        {1, SA_JAM, 0, 0, 0, "A product gets stuck on Conveyor 2"},
        {5, SA_MSG, 0, 0, 0, "Jam detected - alarm, products queue up behind it"},
        {13, SA_RESTART, 0, 0, 0, "The operator clears the jam (RESET)"},
        {19, SA_END, 0, 0, 0, 0}}});
    scenarios.push_back({"Fire emergency", "Smoke alarm, power cut, sprinklers", {
        {0, SA_CAM, 490, 360, 1, "Fire emergency: smoke detector and sprinklers"},
        {4, SA_FIRE, 0, 0, 0, "A fire starts on a machine"},
        {10, SA_MSG, 0, 0, 0, "Smoke detected -> alarm, machinery cut, sprinklers start"},
        {20, SA_MSG, 0, 0, 0, "The sprinklers put out the fire"},
        {24, SA_RESTART, 0, 0, 0, "The operator resets the system after the fire is out"},
        {30, SA_END, 0, 0, 0, 0}}});
    scenarios.push_back({"Forklift battery", "Low battery -> auto charging", {
        {0, SA_SPEED, 1.5f, 0, 0, 0},
        {0, SA_CAM, 230, 230, 1.6f, "Forklift battery: watch the battery bar above the forklift"},
        {3, SA_BATT, 0, 0, 0, "The battery drops to 15%"},
        {6, SA_MSG, 0, 0, 0, "The forklift drives to the charger by itself"},
        {18, SA_MSG, 0, 0, 0, "Charging... then it returns to work"},
        {28, SA_CAM, 490, 360, 1, 0},
        {30, SA_END, 0, 0, 0, 0}}});
}
static bool c2Free() { for (auto& p : prods) if (p.st == P_C2 && !p.jam) return true; return false; }
static void startScenario(int id) {
    if (id < 0 || id >= (int)scenarios.size()) return;
    if (scenId < 0) { svNight = nightMode; sv3d = mode3d; svSpeed = speedF; svCX = camTX; svCY = camTY; svCZ = camTZ; }
    resetAll(); scenId = id; scenStep = 0; scenClock = 0; wAuto = false; scenText = scenarios[id].name;
    addLog(fmt("DEMO %d started: %s", id + 1, scenarios[id].name), 0);
}
static void stopScenario(bool finished) {
    if (scenId < 0) return;
    addLog(finished ? fmt("Demo finished: %s", scenarios[scenId].name) : string("Demo stopped"), 0);
    scenId = -1; wAuto = false; scenText = "";
    nightMode = svNight; mode3d = sv3d; speedF = svSpeed; setCam(svCX, svCY, svCZ);
}
static void updateScenario(float dt) {
    if (scenId < 0) return;
    Scen& sc = scenarios[scenId]; bool blocked = false;
    while (scenStep < (int)sc.steps.size() && scenClock >= sc.steps[scenStep].t) {
        const SStep& st = sc.steps[scenStep];
        if (st.act == SA_RESTART && (fireM >= 0 || (fireAlarm && !fireOut))) { blocked = true; break; }   // wait until safe
        if (st.act == SA_JAM && !c2Free()) { blocked = true; break; }                                      // wait for a product
        switch (st.act) {
        case SA_SPEED: speedF = st.a; break;
        case SA_ESTOP: doEstop(); break;
        case SA_RESTART: restartSystem(); break;
        case SA_FAULT: faultM = (int)st.a; faultTimer = 8.f; addLog(string("FAULT injected: ") + M[faultM].name + " cooling failure", 1); break;
        case SA_JAM: injectJam(); break;
        case SA_FIRE: igniteFire(); break;
        case SA_DEFECT: nextDefect = true; addLog("Next product will be defective", 0); break;
        case SA_BATT: fkBat = 15.f; addLog("TEST: forklift battery set to 15%", 1); break;
        case SA_WALK: wAuto = true; wTX = st.a; wTY = st.b; break;
        case SA_CAM: setCam(st.a, st.b, st.c); break;
        case SA_VIEW3D: mode3d = st.a > .5f; break;
        case SA_NIGHT: nightMode = st.a > .5f; break;
        default: break;
        }
        if (st.msg) scenText = st.msg;
        scenStep++;
        if (st.act == SA_END) { stopScenario(true); return; }
    }
    if (!blocked) scenClock += dt;
}

static void update(float dt) {
    simTime += dt;
    updateScenario(dt);
    updateWorker(dt); updateSafety(dt); updateSpawn(dt); updateProducts(dt); updateArm(dt);
    updateForklift(dt); updateAI(dt); updateThermal(dt); updateFire(dt); updatePower(dt); updateParticles(dt); updateJam(); audioPump();
    if (active(0)) beltOff1 += 70.f * speedF * dt;
    if (active(2)) beltOff2 += 70.f * speedF * dt;
    if (active(0) || active(2)) rollerAng += 70.f * speedF * dt / 12.f;
    if (scanFlash > 0) scanFlash -= dt;
    while (!scanTimes.empty() && scanTimes.front() < simTime - 60.f) scanTimes.pop_front();
    tTotal += dt;                                   // OEE bookkeeping
    if (simRun && !estop && !fireAlarm && !safetyPause && !anyStop() && !jamAlert) { tRun += dt; idealUnits += dt * speedF / 3.4f; }
    bucketT += dt;
    if (bucketT >= 10.f) { bucketT -= 10.f; chartB.push_back(make_pair(nAccepted - lastAcc, nRejected - lastRej)); lastAcc = nAccepted; lastRej = nRejected; if (chartB.size() > 12) chartB.pop_front(); }
    float k = min(1.f, dt * 4.f);
    camX += (camTX - camX) * k; camY += (camTY - camY) * k; camZ += (camTZ - camZ) * k;
}

