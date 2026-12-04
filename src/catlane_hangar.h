// CATLANE - the hangar (build a plane on the squares) and the shop (buy planes and parts).
// This file is included inside namespace catlane, from catlane.cpp.

static const uint16_t C_FLOOR = rgb(36, 73, 170), C_LINE = rgb(73, 109, 170);

// ---------- pictures of the parts, seen from above (the nose points up) ----------
// x, y: the top left corner of the square, s: its size in pixels, body: the colour of the plane
void partIcon(uint8_t t, int x, int y, int s, uint16_t body) {
  auto bar = [&](float fx, float fy, float fw, float fh, uint16_t col) {
    int w = max(1, (int)(fw * s + 0.5f)), h = max(1, (int)(fh * s + 0.5f));
    cv.fillRect(x + (int)(fx * s + 0.5f), y + (int)(fy * s + 0.5f), w, h, col);
  };
  auto edge = [&](float fx, float fy, float fw, float fh) {  // a dark line round it, when there is room
    if (s < 14) return;
    cv.drawRect(x + (int)(fx * s + 0.5f), y + (int)(fy * s + 0.5f), max(1, (int)(fw * s + 0.5f)), max(1, (int)(fh * s + 0.5f)), C_BLACK);
  };
  const PartInfo& part = PARTS[t];
  int cx = x + s / 2, cy = y + s / 2;
  switch (part.kind) {
    case K_COCKPIT:
      bar(0.2f, 0.05f, 0.6f, 0.9f, body); edge(0.2f, 0.05f, 0.6f, 0.9f);
      bar(0.3f, 0.2f, 0.4f, 0.32f, C_GLASS);
      break;
    case K_BODY:
      if (part.kg > 20) { bar(0.2f, 0, 0.6f, 1, body); edge(0.2f, 0, 0.6f, 1); }
      else bar(0.42f, 0, 0.16f, 1, C_STRUT);
      break;
    case K_TANK:
      bar(0.2f, 0, 0.6f, 1, C_TANKC); edge(0.2f, 0, 0.6f, 1);
      bar(0.4f, 0.4f, 0.2f, 0.2f, C_BLACK);
      if (part.power > 1) bar(0.2f, 0.12f, 0.6f, 0.12f, C_TURBO);  // a big tank
      break;
    case K_GYRO:
      bar(0.2f, 0, 0.6f, 1, C_GYROC); edge(0.2f, 0, 0.6f, 1);
      bar(0.38f, 0.38f, 0.24f, 0.24f, C_YELLOW);
      break;
    case K_WING:
      if (part.area > 2.2f) { bar(0, 0.05f, 1, 0.9f, C_JUMBO); edge(0, 0.05f, 1, 0.9f); }
      else if (part.cl0 > 0.3f) bar(0, 0.28f, 1, 0.44f, C_GLIDER);
      else if (part.cl0 < 0.1f) bar(0, 0.03f, 1, 0.94f, C_DELTA);
      else if (part.slope < 0.9f) {  // swept: drawn as a slanted wing
        for (int k = 0; k < 4; k++) bar(k * 0.25f, 0.1f + k * 0.12f, 0.25f, 0.5f, C_SWEPT);
      } else bar(0, 0.15f, 1, 0.7f, C_WINGC);
      if (part.ctrl == 1) bar(0, 0.62f, 1, 0.23f, C_AILERON);
      if (part.ctrl == 2) bar(0, 0.62f, 1, 0.23f, C_FLAPC);
      break;
    case K_TAIL:
      bar(0, 0.3f, 1, 0.4f, C_WINGC);
      bar(0, 0.56f, 1, 0.14f, C_STRUT);
      break;
    case K_FIN:
      bar(0.4f, 0.05f, 0.2f, 0.9f, body); edge(0.4f, 0.05f, 0.2f, 0.9f);
      break;
    case K_PROP:
      bar(0.25f, 0.25f, 0.5f, 0.75f, C_ENGINE); edge(0.25f, 0.25f, 0.5f, 0.75f);
      bar(0, 0.1f, 1, 0.12f, C_SMOKE1);
      if (part.power > 1) bar(0.25f, 0.42f, 0.5f, 0.12f, C_TURBO);  // a turbo prop
      break;
    case K_JET:
      bar(0.25f, 0, 0.5f, 1, C_JETC); edge(0.25f, 0, 0.5f, 1);
      bar(0.3f, 0.04f, 0.4f, 0.14f, C_STRUT);
      bar(0.34f, 0.84f, 0.32f, 0.16f, C_ORANGE);
      if (part.power > 1) bar(0.25f, 0.4f, 0.5f, 0.12f, C_TURBO);  // a turbofan
      break;
    case K_ROCKET:
      bar(0.36f, 0.12f, 0.28f, 0.88f, C_RED); edge(0.36f, 0.12f, 0.28f, 0.88f);
      bar(0.42f, 0, 0.16f, 0.14f, C_WHITE);
      break;
    case K_BRAKE:
      bar(0.42f, 0, 0.16f, 1, C_STRUT);
      bar(0.1f, 0.4f, 0.8f, 0.2f, C_RED);
      break;
    case K_WHEEL: {
      int r = max(2, (int)(s * 0.22f));
      cv.fillCircle(cx, cy, r, C_TYRE);
      cv.fillCircle(cx, cy, max(1, r / 3), C_STRUT);
      break;
    }
    case K_FLOAT:
      bar(0.36f, 0, 0.28f, 1, C_FLOATC); edge(0.36f, 0, 0.28f, 1);
      break;
    case K_BAY:
      bar(0.3f, 0.3f, 0.4f, 0.4f, C_BAYC); edge(0.3f, 0.3f, 0.4f, 0.4f);
      bar(0.36f, 0.42f, 0.09f, 0.09f, C_YELLOW);
      bar(0.56f, 0.42f, 0.09f, 0.09f, C_YELLOW);
      break;
    case K_CARGO:
      bar(0.25f, 0.25f, 0.5f, 0.5f, C_CRATE); edge(0.25f, 0.25f, 0.5f, 0.5f);
      bar(0.25f, 0.46f, 0.5f, 0.08f, C_TRUNK);
      break;
    default: break;
  }
}

// a whole design: the main parts, then what hangs under them
void drawDesign(const uint8_t* d, int x0, int y0, int cell, uint16_t body) {
  for (int l = 0; l < 2; l++)
    for (int r = 0; r < GH; r++)
      for (int c = 0; c < GW; c++) {
        uint8_t t = d[(l * GH + r) * GW + c];
        if (t) partIcon(t, x0 + c * cell, y0 + r * cell, cell, body);
      }
}

// ---------- the hangar ----------
const int HG_X = 24, HG_Y = 17, HG_S = 20;
int curR = 4, curC = 3;
uint8_t curPart = 2;
bool hangarStale = true;  // the numbers must be worked out again
int hmSel = 0;
bool clearAsk = false;

struct HangarInfo {
  float kg, slowest, climb, wing, fuel, comX, liftX;
  int parts;
  bool dead[2][GH][GW];  // parts that are not joined to the cockpit
  const char* hint;
  uint8_t level;  // 0 = fine, 1 = good to know, 2 = it will not fly well like this
};
HangarInfo hi;

// works out the numbers of the plane on the squares, and what is wrong with it
void hangarRefresh() {
  hangarStale = false;
  pl.build(designs[slot]);
  memset(hi.dead, 0, sizeof(hi.dead));
  int ail = 0, tails = 0, fins = 0, shutProp = 0, shutJet = 0, front = 0, back = 0, dead = 0;
  float num = 0, den = 0;
  for (int i = 0; i < pl.n; i++) {
    const PartInfo& part = PARTS[pl.typ[i]];
    if (!pl.alive[i]) {
      hi.dead[isUnder(pl.typ[i]) ? 1 : 0][pl.row[i]][pl.col[i]] = true;
      dead++;
      continue;
    }
    if (part.kind == K_WING) {
      if (part.ctrl == 1) ail++;
      float a = part.area * pl.slope * part.slope;
      num += a * pl.px[i];
      den += a;
    } else if (part.kind == K_TAIL) {
      tails++;
      float a = part.area * 3.2f;
      num += a * pl.px[i];
      den += a;
    } else if (part.kind == K_FIN) fins++;
    else if (part.kind == K_PROP) { if (pl.clearK[i] < 1) shutProp++; }
    else if (part.kind == K_JET || part.kind == K_ROCKET) { if (pl.clearK[i] < 1) shutJet++; }
    else if (part.kind == K_WHEEL) { if (pl.px[i] > pl.com[0]) front++; else back++; }
  }
  apSpeeds();
  hi.parts = partsIn(slot);
  hi.kg = pl.mass;
  hi.slowest = ap.vs;
  hi.wing = pl.area;
  hi.fuel = pl.fuelMax;
  hi.climb = apClimbs(ap.vy) * ap.vy;
  hi.comX = pl.com[0];
  hi.liftX = den > 0 ? num / den : pl.com[0];
  float d = hi.comX - hi.liftX;  // how far the weight is in front of the lift
  hi.level = 2;
  if (hi.parts == 0) { hi.hint = "An empty plane. Pick a part and put it on a square."; hi.level = 1; }
  else if (pl.cock < 0) hi.hint = "No cockpit! The cat needs a seat.";
  else if (dead) hi.hint = "The crossed out parts are not joined to the cockpit.";
  else if (pl.area <= 0) hi.hint = "No wings: it will not fly.";
  else if (!ail) hi.hint = "No ailerons: it cannot roll. Put one far out on each side.";
  else if (!tails) hi.hint = "No tail plane: the nose will not stay where you point it.";
  else if (!fins) hi.hint = "No fin: it will not fly straight.";
  else if (pl.nWheels == 0 && pl.nFloats == 0) hi.hint = "No wheels and no floats: it cannot take off or land.";
  else if (shutProp) hi.hint = "A part stands in front of a propeller: most of its push is lost.";
  else if (shutJet) hi.hint = "A part stands behind a jet or a rocket: most of its push is lost.";
  else if (d < 0.1f) hi.hint = "TAIL HEAVY. The red dot must be in front of the blue arrow: move weight forward.";
  else if (d > 1.6f) hi.hint = "NOSE HEAVY. The nose will not come up: move weight back, or wings forward.";
  else if (pl.nWheels > 0 && back == 0) hi.hint = "All wheels are in front of the weight: it sits on its tail.";
  else if (pl.nWheels > 0 && front == 0) hi.hint = "All wheels are behind the weight: it falls on its nose.";
  else if (fabsf(pl.com[2]) > 0.15f) hi.hint = "One side is heavier than the other: it will roll that way.";
  else if (pl.nEngines == 0) { hi.hint = "No engine: a glider. FREE FLIGHT starts it high up."; hi.level = 1; }
  else if (hi.climb < 0.3f) hi.hint = "TOO HEAVY for its engines: it cannot climb.";
  else if (hi.climb < 1.5f) { hi.hint = "It climbs slowly. More engine, more wing or less weight."; hi.level = 1; }
  else { hi.hint = "Ready to fly!"; hi.level = 0; }
}

void nextPart(int dir) {
  for (int k = 0; k < N_PARTS; k++) {
    curPart = (uint8_t)((curPart - 1 + dir + (N_PARTS - 1)) % (N_PARTS - 1) + 1);
    if (owned[curPart] > 0) return;
  }
}

void takeOff(int r, int c, int layer) {
  uint8_t* d = designs[slot];
  d[(layer * GH + r) * GW + c] = 0;
  if (layer == 0) d[(GH + r) * GW + c] = 0;  // what hung under it goes too
}

// one part on one square. quiet: say nothing when it cannot be done
bool putOn(int r, int c, uint8_t t, bool quiet = false) {
  int layer = isUnder(t) ? 1 : 0;
  uint8_t* d = designs[slot];
  uint8_t& cell = d[(layer * GH + r) * GW + c];
  if (layer == 1 && !d[r * GW + c]) {
    if (!quiet) say("It hangs under another part", C_RED, 200);
    return false;
  }
  if (PARTS[t].kind == K_COCKPIT) {  // a plane has one cockpit: put it down again and it moves there
    for (int rr = 0; rr < GH; rr++)
      for (int cc = 0; cc < GW; cc++)
        if (d[rr * GW + cc] == t && (rr != r || cc != c)) takeOff(rr, cc, 0);
  } else if (countIn(slot, t) >= owned[t]) {
    if (!quiet) say("No more of these. The shop has them.", C_RED, 200);
    return false;
  }
  if (!cell && partsIn(slot) >= MAXP) {
    if (!quiet) say("A plane cannot carry more parts", C_RED, 200);
    return false;
  }
  cell = t;
  return true;
}

// A: put the part on the square, or take it off if it is there already
void putHere() {
  uint8_t t = curPart;
  int layer = isUnder(t) ? 1 : 0, mc = GW - 1 - curC;
  bool two = mirror && mc != curC && PARTS[t].kind != K_COCKPIT;
  uint8_t* d = designs[slot];
  if (d[(layer * GH + curR) * GW + curC] == t) {
    takeOff(curR, curC, layer);
    if (two && d[(layer * GH + curR) * GW + mc] == t) takeOff(curR, mc, layer);
    beep(400, 40);
    lg::add("catlane take %s r=%d c=%d", PARTS[t].name, curR, curC);
  } else {
    if (!putOn(curR, curC, t)) return;
    if (two && d[(layer * GH + curR) * GW + mc] != t) putOn(curR, mc, t, true);
    beep(700, 40);
    lg::add("catlane put %s r=%d c=%d", PARTS[t].name, curR, curC);
  }
  dirtyDesigns = true;
  hangarStale = true;
}

// hold A: the square is empty again
void clearHere() {
  int mc = GW - 1 - curC;
  takeOff(curR, curC, 0);
  if (mirror && mc != curC) takeOff(curR, mc, 0);
  beep(300, 80);
  dirtyDesigns = true;
  hangarStale = true;
  lg::add("catlane clear r=%d c=%d", curR, curC);
}

void openHangar() {
  screen = S_HANGAR;
  screenT = 0;
  hangarStale = true;
  if (owned[curPart] == 0) nextPart(1);
}

void drawHangar() {
  char s[64], nm[24];
  cv.fillRect(0, 0, W, H, C_BLACK);
  planeName(slot, nm, sizeof(nm));
  snprintf(s, sizeof(s), "HANGAR  plane %d of %d: %s", slot + 1, N_SLOTS, nm);
  text(s, 4, 4, &fonts::Font0, SLOT_COL[slot], textdatum_t::top_left);
  snprintf(s, sizeof(s), "$%d", money);
  text(s, 316, 4, &fonts::Font0, C_YELLOW, textdatum_t::top_right);

  // the floor and its squares
  cv.fillRect(HG_X, HG_Y, GW * HG_S + 1, GH * HG_S + 1, C_FLOOR);
  for (int c = 0; c <= GW; c++) cv.drawFastVLine(HG_X + c * HG_S, HG_Y, GH * HG_S + 1, C_LINE);
  for (int r = 0; r <= GH; r++) cv.drawFastHLine(HG_X, HG_Y + r * HG_S, GW * HG_S + 1, C_LINE);
  for (int l = 0; l < 2; l++)
    for (int r = 0; r < GH; r++)
      for (int c = 0; c < GW; c++) {
        uint8_t t = designs[slot][(l * GH + r) * GW + c];
        if (!t) continue;
        int x = HG_X + c * HG_S + 1, y = HG_Y + r * HG_S + 1;
        partIcon(t, x, y, HG_S - 1, SLOT_COL[slot]);
        if (hi.dead[l][r][c]) {
          cv.drawLine(x, y, x + HG_S - 2, y + HG_S - 2, C_RED);
          cv.drawLine(x + HG_S - 2, y, x, y + HG_S - 2, C_RED);
        }
      }
  // the cursor, and the square on the other side that gets the same part
  int mc = GW - 1 - curC;
  if (mirror && mc != curC) cv.drawRect(HG_X + mc * HG_S, HG_Y + curR * HG_S, HG_S + 1, HG_S + 1, C_GREY);
  uint16_t cc = (frameNo / 4) % 2 ? C_YELLOW : C_WHITE;
  cv.drawRect(HG_X + curC * HG_S, HG_Y + curR * HG_S, HG_S + 1, HG_S + 1, cc);
  cv.drawRect(HG_X + curC * HG_S + 1, HG_Y + curR * HG_S + 1, HG_S - 1, HG_S - 1, cc);

  // beside the squares: where the nose is, where the weight is (red dot) and where the lift is (blue arrow)
  cv.fillTriangle(6, HG_Y + 10, 18, HG_Y + 10, 12, HG_Y, C_GREY);
  text("NOSE", 12, HG_Y + 13, &fonts::Font0, C_GREY);
  if (pl.cock >= 0 && pl.area > 0) {
    int yw = HG_Y + (int)((4 - hi.comX) * HG_S) + HG_S / 2, yl = HG_Y + (int)((4 - hi.liftX) * HG_S) + HG_S / 2;
    yw = constrain(yw, HG_Y + 26, HG_Y + GH * HG_S);
    yl = constrain(yl, HG_Y + 26, HG_Y + GH * HG_S);
    cv.fillTriangle(12, yl - 5, 12, yl + 5, 22, yl, C_CYAN);
    cv.fillCircle(7, yw, 4, C_RED);
  }

  // on the right: the part in your hand, the numbers of the plane, and what is wrong with it
  const int px = 172;
  const PartInfo& part = PARTS[curPart];
  cv.fillRect(px, HG_Y, 24, 24, C_FLOOR);
  partIcon(curPart, px + 2, HG_Y + 2, 20, SLOT_COL[slot]);
  text(part.name, px + 30, HG_Y, &fonts::Font2, C_WHITE, textdatum_t::top_left);
  snprintf(s, sizeof(s), "%d of %d left  %d kg", owned[curPart] - countIn(slot, curPart), owned[curPart], (int)part.kg);
  text(s, px + 30, HG_Y + 16, &fonts::Font0, C_GREY, textdatum_t::top_left);
  cv.drawFastHLine(px, HG_Y + 29, 144, C_DARK);
  int y = HG_Y + 34;
  auto row = [&](const char* name, const char* val) {
    text(name, px, y, &fonts::Font0, C_GREY, textdatum_t::top_left);
    text(val, px + 144, y, &fonts::Font0, C_WHITE, textdatum_t::top_right);
    y += 11;
  };
  snprintf(s, sizeof(s), "%d kg", (int)(hi.kg + 0.5f));
  row("WEIGHT", s);
  if (hi.slowest < 500) snprintf(s, sizeof(s), "%d km/h", (int)(hi.slowest * 3.6f + 0.5f));
  else snprintf(s, sizeof(s), "-");
  row("SLOWEST IT FLIES", s);
  if (hi.slowest < 500 && pl.nEngines > 0) snprintf(s, sizeof(s), "%.1f m/s", hi.climb);
  else snprintf(s, sizeof(s), "-");
  row("CLIMBS", s);
  snprintf(s, sizeof(s), "%.1f m2", hi.wing);
  row("WING", s);
  snprintf(s, sizeof(s), "%d kg", (int)hi.fuel);
  row("FUEL", s);
  snprintf(s, sizeof(s), "%d of %d", hi.parts, MAXP);
  row("PARTS", s);
  cv.drawFastHLine(px, y + 1, 144, C_DARK);
  uint16_t hc = hi.level == 0 ? C_GREEN : hi.level == 1 ? C_YELLOW : C_ORANGE;
  if (sayT > 0) wrapText(sayMsg, px, y + 6, 24, 10, &fonts::Font0, sayCol);
  else wrapText(hi.hint, px, y + 6, 24, 10, &fonts::Font0, hc);

  // along the bottom: every kind of part you own
  int k = 0;
  for (int t = 1; t < N_PARTS; t++) {
    if (owned[t] == 0) continue;
    int x = 6 + k * 16;
    cv.fillRect(x, 201, 15, 15, C_FLOOR);
    partIcon(t, x, 201, 15, SLOT_COL[slot]);
    if (t == curPart) {
      cv.drawRect(x - 1, 200, 17, 17, C_YELLOW);
      cv.drawRect(x - 2, 199, 19, 19, C_YELLOW);
    }
    k++;
  }
  if (pad::present) hints("A: PUT / TAKE", "B: NEXT PART", "START: MENU");
  else hints("A: SQUARE", "B: PUT / MENU", "C: PART");
}

void hangarLoop() {
  if (hangarStale) hangarRefresh();
  bool menu = false;
  if (rep(pad::Up)) curR = (curR + GH - 1) % GH;
  if (rep(pad::Down)) curR = (curR + 1) % GH;
  if (rep(pad::Left)) curC = (curC + GW - 1) % GW;
  if (rep(pad::Right)) curC = (curC + 1) % GW;
  if (pad::B.wasPressed()) { nextPart(1); beep(600, 15); }
  if (pad::Select.wasPressed()) { nextPart(-1); beep(600, 15); }
  if (pad::A.wasHold()) clearHere();
  else if (pad::A.wasPressed()) putHere();
  if (pad::Start.wasPressed()) menu = true;
  // without the gamepad: A walks over the squares, B puts, C picks the part
  if (rep(M5.BtnA)) {
    curC++;
    if (curC >= GW) { curC = 0; curR = (curR + 1) % GH; }
  }
  if (rep(M5.BtnC)) { nextPart(1); beep(600, 15); }
  if (M5.BtnB.wasHold()) menu = true;
  else if (M5.BtnB.wasClicked()) putHere();
  if (menu) {
    screen = S_HMENU;
    screenT = 0;
    hmSel = 0;
    clearAsk = false;
    beep(500, 40);
  }
  drawHangar();
}

void openLook();
void openMissions();
void openHome();
void testFlight();

void hangarMenuLoop() {
  static char mirrorLine[20], clearLine[28];
  snprintf(mirrorLine, sizeof(mirrorLine), "BOTH SIDES: %s", mirror ? "ON" : "OFF");
  snprintf(clearLine, sizeof(clearLine), "%s", clearAsk ? "SURE? PRESS AGAIN" : "EMPTY THIS PLANE");
  const char* items[] = {"TEST FLIGHT", "MISSIONS", "NEXT PLANE", mirrorLine, "LOOK AT IT", clearLine, "LEAVE THE HANGAR"};
  const int n = 7;
  int was = hmSel;
  int pick = listKeys(hmSel, n);
  if (hmSel != was) clearAsk = false;
  if (pick == -2) { screen = S_HANGAR; screenT = 0; }
  else if (pick == 0) { saveDesigns(); testFlight(); return; }
  else if (pick == 1) { saveDesigns(); openMissions(); return; }
  else if (pick == 2) {
    slot = (slot + 1) % N_SLOTS;
    hangarStale = true;
    lg::add("catlane hangar plane=%d", slot + 1);
  } else if (pick == 3) {
    mirror = !mirror;
    lg::add("catlane both sides=%d", (int)mirror);
  } else if (pick == 4) { openLook(); return; }
  else if (pick == 5) {
    if (!clearAsk) clearAsk = true;
    else {
      memset(designs[slot], 0, CELLS);
      dirtyDesigns = true;
      hangarStale = true;
      clearAsk = false;
      beep(300, 150);
      lg::add("catlane emptied plane=%d", slot + 1);
    }
  } else if (pick == 6) { saveDesigns(); saveProgress(); openHome(); return; }
  if (hangarStale) hangarRefresh();
  drawHangar();
  panel(70, 34, 180, n * 20 + 12);
  drawList(items, n, hmSel, 78, 40, 164, 20);
}

// ---------- the shop ----------
int shopTab = 0;            // 0 = planes, 1 = parts
int shopSel[2] = {0, 0}, shopTop = 0;
bool shopStale = true;
float shopKg = 0, shopSlow = 0, shopClimb = 0, shopFuel = 0;
uint8_t shopDesign[CELLS];
uint8_t buyable[N_PARTS];
int nBuyable = 0;

// one line about every part
static const char* const PART_HELP[N_PARTS] = {
  "",
  "The cat sits here. Every plane needs one. It holds a little fuel.",
  "Joins parts together.",
  "A light and thin way to join parts.",
  "Lifts the plane. More wing: it flies slower and climbs better.",
  "A lot of lift and little drag, but it breaks when you pull hard.",
  "For fast planes. Very strong, and it stalls late.",
  "A wing that rolls the plane. Put one far out on each side.",
  "A wing with a flap. More lift for take-off and landing: SELECT.",
  "Goes at the back. Holds the nose steady and steers up and down.",
  "Goes at the back. Holds the plane straight and steers left and right.",
  "Strong when slow, weak when fast. Nothing may stand in front of it.",
  "Fast and thirsty: bring a fuel tank. Nothing may stand behind it.",
  "A huge push for 5 seconds, once. A + B fires it.",
  "45 kg more fuel.",
  "Hangs under a part. For runways and grass.",
  "Hangs under a part. For taking off from water and landing on it.",
  "Slows the plane in the air: hold B with the gas off.",
  "Hangs under a part. Holds two catombs: START drops one.",
  "Hangs under a part. Heavy! Some jobs want one delivered.",
  "Steadies the plane, and levels the wings when you let go.",
  "A wing for speed: little drag, and it stalls late. Slow planes need more of it.",
  "A huge, strong wing. Lifts heavy planes, but it is draggy.",
  "A propeller with 1.6 times the push. Also 1.6 times as thirsty.",
  "A jet with 1.6 times the push. Very thirsty: bring a big tank.",
  "90 kg more fuel: twice a fuel tank.",
};

void openShop() {
  screen = S_SHOP;
  screenT = 0;
  shopStale = true;
  nBuyable = 0;
  for (int t = 1; t < N_PARTS; t++)
    if (PARTS[t].price > 0) buyable[nBuyable++] = t;
}

void buyPlane(int i) {
  const ShopPlane& sp = PLANES[i];
  int to = -1;
  for (int s = 0; s < N_SLOTS && to < 0; s++)
    if (slotEmpty(s)) to = s;
  if (to < 0) { say("No room: empty a plane in the hangar first", C_RED, 200); return; }
  if (money < sp.price) { say("Not enough money", C_RED, 200); return; }
  money -= sp.price;
  parseDesign(sp.design, designs[to]);
  for (int k = 0; k < CELLS; k++)
    if (designs[to][k] && owned[designs[to][k]] < 250) owned[designs[to][k]]++;
  slot = to;
  dirtyDesigns = true;
  saveProgress();
  saveDesigns();
  say("Bought! The plane and its parts are in the hangar.", C_GREEN);
  beep(1047, 200);
  lg::add("catlane buy plane %s money=%d", sp.name, money);
}

void buyPart(uint8_t t) {
  if (money < PARTS[t].price) { say("Not enough money", C_RED, 200); return; }
  if (owned[t] >= 250) return;
  money -= PARTS[t].price;
  owned[t]++;
  saveProgress();
  beep(880, 80);
  lg::add("catlane buy part %s money=%d", PARTS[t].name, money);
}

void drawShop() {
  char s[64];
  cv.fillRect(0, 0, W, H, C_BLACK);
  text("SHOP", 4, 2, &fonts::Font2, C_CYAN, textdatum_t::top_left);
  for (int t = 0; t < 2; t++) {
    bool on = t == shopTab;
    cv.fillRoundRect(60 + t * 70, 2, 64, 16, 5, on ? C_YELLOW : C_DARK);
    text(t ? "PARTS" : "PLANES", 92 + t * 70, 6, &fonts::Font0, on ? C_BLACK : C_WHITE);
  }
  snprintf(s, sizeof(s), "$%d", money);
  text(s, 316, 2, &fonts::Font2, C_YELLOW, textdatum_t::top_right);

  // the list on the left. Under the things to buy: the other list, and the way out
  int count = shopTab == 0 ? N_PLANES : nBuyable, n = count + 2, cur = shopSel[shopTab];
  const int rows = 10, lh = 18, y0 = 24;
  if (cur < shopTop) shopTop = cur;
  if (cur >= shopTop + rows) shopTop = cur - rows + 1;
  for (int k = 0; k < rows && shopTop + k < n; k++) {
    int i = shopTop + k, y = y0 + k * lh;
    bool on = i == cur;
    if (on) cv.fillRoundRect(2, y, 158, lh - 2, 5, C_YELLOW);
    uint16_t col = on ? C_BLACK : C_WHITE;
    if (i >= count) {
      text(i > count ? "LEAVE THE SHOP" : shopTab == 0 ? "SEE THE PARTS" : "SEE THE PLANES", 81, y, &fonts::Font2, on ? C_BLACK : C_CYAN);
      continue;
    }
    if (shopTab == 0) {
      text(PLANES[i].name, 6, y, &fonts::Font2, col, textdatum_t::top_left);
      snprintf(s, sizeof(s), "$%d", PLANES[i].price);
    } else {
      uint8_t t = buyable[i];
      cv.fillRect(4, y + 1, 14, 14, C_FLOOR);
      partIcon(t, 4, y + 1, 14, SLOT_COL[0]);
      text(PARTS[t].name, 22, y, &fonts::Font2, col, textdatum_t::top_left);
      snprintf(s, sizeof(s), "$%d", PARTS[t].price);
    }
    text(s, 157, y + 4, &fonts::Font0, on ? C_BLACK : C_YELLOW, textdatum_t::top_right);
  }

  // on the right: the thing the cursor is on
  const int px = 166;
  if (cur < count && shopTab == 0) {
    const ShopPlane& sp = PLANES[cur];
    cv.fillRect(px, 24, GW * 10 + 2, GH * 10 + 2, C_FLOOR);
    drawDesign(shopDesign, px + 1, 25, 10, SLOT_COL[cur % N_SLOTS]);
    int y = 26;
    auto row = [&](const char* v) {
      text(v, px + 78, y, &fonts::Font0, C_WHITE, textdatum_t::top_left);
      y += 12;
    };
    snprintf(s, sizeof(s), "%d kg", (int)(shopKg + 0.5f));
    row(s);
    snprintf(s, sizeof(s), "slow %d km/h", (int)(shopSlow * 3.6f + 0.5f));
    row(s);
    if (pl.nEngines > 0) snprintf(s, sizeof(s), "up %.1f m/s", shopClimb);
    else snprintf(s, sizeof(s), "no engine");
    row(s);
    snprintf(s, sizeof(s), "fuel %d kg", (int)shopFuel);
    row(s);
    y = wrapText(sp.blurb, px, 122, 25, 10, &fonts::Font0, C_WHITE);
    wrapText("You get the plane, and all its parts to build with.", px, y + 4, 25, 10, &fonts::Font0, C_GREY);
  } else if (cur < count) {
    uint8_t t = buyable[cur];
    const PartInfo& part = PARTS[t];
    cv.fillRect(px, 24, 44, 44, C_FLOOR);
    partIcon(t, px + 2, 26, 40, SLOT_COL[0]);
    snprintf(s, sizeof(s), "you have %d", owned[t]);
    text(s, px + 52, 26, &fonts::Font0, C_WHITE, textdatum_t::top_left);
    snprintf(s, sizeof(s), "%d kg", (int)part.kg);
    text(s, px + 52, 38, &fonts::Font0, C_GREY, textdatum_t::top_left);
    if (part.area > 0 && part.kind == K_WING) {
      snprintf(s, sizeof(s), "%.1f m2 of wing", part.area);
      text(s, px + 52, 50, &fonts::Font0, C_GREY, textdatum_t::top_left);
    }
    wrapText(PART_HELP[t], px, 78, 25, 10, &fonts::Font0, C_WHITE);
  }
  if (sayT > 0) drawSay(200);
  if (pad::present) hints("< > OTHER LIST", "A: BUY", "B: LEAVE");
  else hints("UP", "BUY", "DOWN");
}

void shopLoop() {
  int count = shopTab == 0 ? N_PLANES : nBuyable;
  int was = shopSel[shopTab];
  if (kLeft() || kRight()) {
    shopTab = 1 - shopTab;
    shopStale = true;
    beep(600, 15);
    count = shopTab == 0 ? N_PLANES : nBuyable;
    was = shopSel[shopTab];
  }
  int pick = listKeys(shopSel[shopTab], count + 2);
  if (shopSel[shopTab] != was) shopStale = true;
  if (pick == -2 || pick == count + 1) {
    saveProgress();
    openHome();
    return;
  }
  if (pick == count) {
    shopTab = 1 - shopTab;
    shopStale = true;
  } else if (pick >= 0) {
    if (shopTab == 0) buyPlane(pick);
    else buyPart(buyable[pick]);
    shopStale = true;
  }
  if (shopStale && shopTab == 0 && shopSel[0] < N_PLANES) {  // the numbers of the plane the cursor is on
    parseDesign(PLANES[shopSel[0]].design, shopDesign);
    pl.build(shopDesign);
    apSpeeds();
    shopKg = pl.mass;
    shopSlow = ap.vs;
    shopClimb = apClimbs(ap.vy) * ap.vy;
    shopFuel = pl.fuelMax;
  }
  shopStale = false;
  drawShop();
}
