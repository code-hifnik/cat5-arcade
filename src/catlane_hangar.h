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
      if (part.ctrl == 1) bar(0.3f, 0.66f, 0.4f, 0.16f, C_AUTO);  // an autopilot
      break;
    case K_BODY:
      if (part.ctrl == 1) {  // a nose cone
        bar(0.4f, 0.05f, 0.2f, 0.3f, C_WHITE);
        bar(0.3f, 0.35f, 0.4f, 0.3f, body);
        bar(0.2f, 0.65f, 0.6f, 0.35f, body);
      } else if (part.kg > 20) { bar(0.2f, 0, 0.6f, 1, body); edge(0.2f, 0, 0.6f, 1); }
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
      if (part.letter == 'Z') { bar(0, 0.15f, 1, 0.7f, C_STUNT); bar(0.4f, 0.15f, 0.2f, 0.7f, C_WHITE); }
      else if (part.area > 2.2f) { bar(0, 0.05f, 1, 0.9f, C_JUMBO); edge(0, 0.05f, 1, 0.9f); }
      else if (part.cl0 > 0.3f) bar(0, 0.28f, 1, 0.44f, C_GLIDER);
      else if (part.cl0 < 0.1f) bar(0, 0.03f, 1, 0.94f, C_DELTA);
      else if (part.slope < 0.9f) {  // swept: drawn as a slanted wing
        for (int k = 0; k < 4; k++) bar(k * 0.25f, 0.1f + k * 0.12f, 0.25f, 0.5f, C_SWEPT);
      } else bar(0, 0.15f, 1, 0.7f, C_WINGC);
      if (part.ctrl == 1) bar(0, 0.62f, 1, 0.23f, C_AILERON);
      if (part.ctrl == 2) bar(0, 0.62f, 1, 0.23f, C_FLAPC);
      break;
    case K_TAIL:
      if (part.area > 1.5f) bar(0, 0.1f, 1, 0.75f, C_WINGC);
      else bar(0, 0.3f, 1, 0.4f, C_WINGC);
      bar(0, part.area > 1.5f ? 0.71f : 0.56f, 1, 0.14f, C_STRUT);
      break;
    case K_FIN:
      bar(0.4f, 0.05f, 0.2f, 0.9f, body); edge(0.4f, 0.05f, 0.2f, 0.9f);
      break;
    case K_PROP:
      if (part.ctrl == 1) {  // a push prop: the blades are at the back
        bar(0.25f, 0, 0.5f, 0.75f, C_ENGINE); edge(0.25f, 0, 0.5f, 0.75f);
        bar(0, 0.78f, 1, 0.12f, C_SMOKE1);
        break;
      }
      if (part.power < 1) {
        bar(0.35f, 0.3f, 0.3f, 0.6f, C_ENGINE);
        bar(0.15f, 0.18f, 0.7f, 0.12f, C_SMOKE1);
        break;
      }
      bar(0.25f, 0.25f, 0.5f, 0.75f, C_ENGINE); edge(0.25f, 0.25f, 0.5f, 0.75f);
      bar(0, 0.1f, 1, 0.12f, C_SMOKE1);
      if (part.power > 1) bar(0.25f, 0.42f, 0.5f, 0.12f, C_TURBO);  // a turbo prop
      break;
    case K_JET:
      if (part.power < 1) {  // a mini jet
        bar(0.36f, 0.1f, 0.28f, 0.75f, C_JETC);
        bar(0.4f, 0.8f, 0.2f, 0.14f, C_ORANGE);
        break;
      }
      bar(0.25f, 0, 0.5f, 1, C_JETC); edge(0.25f, 0, 0.5f, 1);
      bar(0.3f, 0.04f, 0.4f, 0.14f, C_STRUT);
      bar(0.34f, 0.84f, 0.32f, 0.16f, C_ORANGE);
      if (part.power > 1) bar(0.25f, 0.4f, 0.5f, 0.12f, C_TURBO);  // a turbofan
      break;
    case K_ROCKET:
      if (part.power > 1) { bar(0.2f, 0.2f, 0.6f, 0.8f, C_RED); bar(0.2f, 0.5f, 0.6f, 0.12f, C_YELLOW); }
      bar(0.36f, 0.12f, 0.28f, 0.88f, C_RED); if (part.power <= 1) edge(0.36f, 0.12f, 0.28f, 0.88f);
      bar(0.42f, 0, 0.16f, 0.14f, C_WHITE);
      break;
    case K_BRAKE:
      bar(0.42f, 0, 0.16f, 1, C_STRUT);
      bar(0.1f, 0.4f, 0.8f, 0.2f, C_RED);
      break;
    case K_WHEEL: {
      int r = max(2, (int)(s * (part.ctrl == 3 ? 0.4f : 0.22f)));
      if (part.ctrl == 1) bar(0.1f, 0.1f, 0.8f, 0.14f, C_TURBO);  // it folds
      cv.fillCircle(cx, cy, r, C_TYRE);
      cv.fillCircle(cx, cy, max(1, r / 3), C_STRUT);
      break;
    }
    case K_FLOAT:
      bar(0.36f, 0, 0.28f, 1, C_FLOATC); edge(0.36f, 0, 0.28f, 1);
      if (part.ctrl == 1) { bar(0.2f, 0.12f, 0.6f, 0.18f, C_TYRE); bar(0.2f, 0.7f, 0.6f, 0.18f, C_TYRE); }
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
    case K_SMOKE:
      bar(0.42f, 0, 0.16f, 1, C_STRUT);
      bar(0.3f, 0.2f, 0.4f, 0.5f, C_YELLOW);
      bar(0.15f, 0.74f, 0.7f, 0.2f, C_SMOKE1);
      break;
    default: break;
  }
}

// ---------- the hangar ----------
// The plane stands on a building table. You build on one of three floors, each a metre above the other.
// The table is shown in 3D, or flat (2D): one floor, seen from straight above. Hold SELECT to change it.
const int HG_X = 0, HG_Y = 15, HG_W = 170, HG_H = 182;  // the window with the table
const int FT_X = 25, FT_Y = 16, FT_S = 20;              // the flat table: its corner, and the size of a square
int curR = 4, curC = 3, curF = 0;  // the square, and the floor you build on
uint8_t curPart = 2;
bool hangarStale = true;  // the numbers must be worked out again
int hmSel = 0;
bool hgArmed = false;     // the key that opened the hangar was let go: from now on keys build
bool clearAsk = false;

struct HangarInfo {
  float kg, slowest, climb, wing, fuel, comX, liftX;
  int parts;
  const char* hint;
  uint8_t level;  // 0 = fine, 1 = good to know, 2 = it will not fly well like this
};
HangarInfo hi;

// works out the numbers of the plane on the squares, and what is wrong with it
void hangarRefresh() {
  hangarStale = false;
  pl.build(designs[slot]);
  int ail = 0, tails = 0, fins = 0, shutProp = 0, shutPush = 0, shutJet = 0, plainFloats = 0, plainWheels = 0, front = 0, back = 0, dead = 0;
  float num = 0, den = 0;
  for (int i = 0; i < pl.n; i++) {
    const PartInfo& part = PARTS[pl.typ[i]];
    if (!pl.alive[i]) {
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
    else if (part.kind == K_PROP) { if (pl.clearK[i] < 1) (part.ctrl == 1 ? shutPush : shutProp)++; }
    else if (part.kind == K_JET || part.kind == K_ROCKET) { if (pl.clearK[i] < 1) shutJet++; }
    else if (part.kind == K_WHEEL) { plainWheels++; if (pl.px[i] > pl.com[0]) front++; else back++; }
    else if (part.kind == K_FLOAT && part.ctrl == 1) {  // a WHEEL FLOAT has a wheel at each end
      if (pl.px[i] + FLOAT_FRONT > pl.com[0]) front++;
      if (pl.px[i] - FLOAT_BACK < pl.com[0]) back++;
    } else if (part.kind == K_FLOAT) plainFloats++;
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
  // engines high above the weight push the nose down
  float push = 0, high = 0;
  for (int i = 0; i < pl.n; i++) {
    uint8_t k = kindOf(pl.typ[i]);
    if (!pl.alive[i] || (k != K_PROP && k != K_JET)) continue;
    float f = (k == K_PROP ? PROP_PUSH : JET_PUSH) * PARTS[pl.typ[i]].power * pl.clearK[i];
    push += f;
    high += f * (pl.py[i] - pl.com[1]);
  }
  hi.level = 2;
  if (hi.parts == 0) { hi.hint = "An empty plane. Pick a part and put it on a square."; hi.level = 1; }
  else if (pl.cock < 0) hi.hint = "No cockpit! The cat needs a seat.";
  else if (dead) hi.hint = "What blinks red is not joined to the cockpit.";
  else if (pl.area <= 0) hi.hint = "No wings: it will not fly.";
  else if (!ail) hi.hint = "No ailerons: it cannot roll. Put one far out on each side.";
  else if (!tails) hi.hint = "No tail plane: the nose will not stay where you point it.";
  else if (!fins) hi.hint = "No fin: it will not fly straight.";
  else if (pl.nWheels == 0 && pl.nFloats == 0) hi.hint = "No wheels and no floats: it cannot take off or land.";
  else if (shutProp) hi.hint = "A part stands in front of a propeller: most of its push is lost.";
  else if (shutPush) hi.hint = "A part stands behind a push prop: most of its push is lost.";
  else if (shutJet) hi.hint = "A part stands behind a jet or a rocket: most of its push is lost.";
  else if (d < 0.1f) hi.hint = "TAIL HEAVY. The red dot must be in front of the blue arrow: move weight forward.";
  else if (d > 1.6f) hi.hint = "NOSE HEAVY. The nose will not come up: move weight back, or wings forward.";
  else if (plainFloats && plainWheels) hi.hint = "Wheels and floats together: the floats drag on the runway. Take WHEEL FLOATS.";
  else if (pl.nWheels > 0 && back == 0) hi.hint = "All wheels are in front of the weight: it sits on its tail.";
  else if (pl.nWheels > 0 && front == 0) hi.hint = "All wheels are behind the weight: it falls on its nose.";
  else if (fabsf(pl.com[2]) > 0.15f) hi.hint = "One side is heavier than the other: it will roll that way.";
  else if (pl.nEngines == 0) { hi.hint = "No engine: a glider. FREE FLIGHT starts it high up."; hi.level = 1; }
  else if (hi.climb < 0.3f) hi.hint = "TOO HEAVY for its engines: it cannot climb.";
  else if (hi.climb < 1.5f) { hi.hint = "It climbs slowly. More engine, more wing or less weight."; hi.level = 1; }
  else if (push > 0 && high / push > 0.5f) { hi.hint = "The engines sit high above the weight: they push the nose down."; hi.level = 1; }
  else if (pl.nFold > 0 && !pl.autoGear) {
    hi.hint = "Ready to fly! YOU fold the wheels in and out. An AUTO COCKPIT does it by itself.";
    hi.level = 0;
  } else { hi.hint = "Ready to fly!"; hi.level = 0; }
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
  int layer = isUnder(t) ? 1 : layerOf(curF);
  uint8_t* d = designs[slot];
  uint8_t& cell = d[(layer * GH + r) * GW + c];
  if (layer == 1 && !d[r * GW + c]) {
    if (!quiet) say("It hangs under a part of floor 1", C_RED, 200);
    return false;
  }
  if (PARTS[t].kind == K_COCKPIT) {  // a plane has one cockpit: put one down again and it moves there
    for (int l = 0; l < LAYERS; l++)
      for (int rr = 0; rr < GH; rr++)
        for (int cc = 0; cc < GW; cc++) {
          uint8_t o = d[(l * GH + rr) * GW + cc];
          if (o && PARTS[o].kind == K_COCKPIT && (l != layer || rr != r || cc != c)) takeOff(rr, cc, l);
        }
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
  int layer = isUnder(t) ? 1 : layerOf(curF), mc = GW - 1 - curC;
  bool two = mirror && mc != curC && PARTS[t].kind != K_COCKPIT;
  uint8_t* d = designs[slot];
  if (d[(layer * GH + curR) * GW + curC] == t) {
    takeOff(curR, curC, layer);
    if (two && d[(layer * GH + curR) * GW + mc] == t) takeOff(curR, mc, layer);
    beep(400, 40);
    lg::add("catlane take %s f=%d r=%d c=%d", PARTS[t].name, curF + 1, curR, curC);
  } else {
    if (!putOn(curR, curC, t)) return;
    if (two && d[(layer * GH + curR) * GW + mc] != t) putOn(curR, mc, t, true);
    beep(700, 40);
    lg::add("catlane put %s f=%d r=%d c=%d", PARTS[t].name, curF + 1, curR, curC);
  }
  dirtyDesigns = true;
  hangarStale = true;
}

// hold A: the square is empty again (on this floor)
void clearHere() {
  int mc = GW - 1 - curC, layer = isUnder(curPart) ? 1 : layerOf(curF);
  takeOff(curR, curC, layer);
  if (mirror && mc != curC) takeOff(curR, mc, layer);
  beep(300, 80);
  dirtyDesigns = true;
  hangarStale = true;
  lg::add("catlane clear f=%d r=%d c=%d", curF + 1, curR, curC);
}

void nextFloor() {
  curF = (curF + 1) % FLOORS;
  beep(500 + 120 * curF, 40);
  lg::add("catlane floor=%d", curF + 1);
}

// 2D or 3D: only the picture changes, not the plane
void switchView() {
  flat = !flat;
  say(flat ? "2D: one floor, seen from above" : "3D: the whole plane", C_YELLOW);
  beep(flat ? 500 : 900, 60);
  lg::add("catlane build view=%s", flat ? "2D" : "3D");
}

void openHangar() {
  screen = S_HANGAR;
  screenT = 0;
  hangarStale = true;
  hgArmed = false;
  if (owned[curPart] == 0) nextPart(1);
}

// the table in 3D, with the plane, and the cursor: a cube where A puts the part
void drawTable(bool hang) {
  bench(pl, HG_X, HG_Y, HG_W, HG_H, 15.5f, 0.3f, hang ? 0 : curF, hang);
  static const float ONE[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}, ZERO[3] = {0, 0, 0};
  setFrame(ZERO, ONE);
  float cy = hang ? -0.95f : curF * FLOOR_H, ch = hang ? 0.4f : 0.5f;
  int mc = GW - 1 - curC;
  wire = true;
  if (mirror && mc != curC) box(4 - curR, cy, mc - 3, 0.5f, ch, 0.5f, C_GREY);
  box(4 - curR, cy, curC - 3, 0.5f, ch, 0.5f, (frameNo / 4) % 2 ? C_YELLOW : C_WHITE);
  wire = false;
  // along the left side: where the weight is (red dot) and where the lift is (blue arrow)
  int x, y;
  if (toScreen(5.0f, -0.5f, 0, x, y)) text("NOSE", x, y - 8, &fonts::Font0, C_GREY);
  if (pl.cock >= 0 && pl.area > 0) {
    if (toScreen(clampf(hi.liftX, -4.5f, 4.5f), -0.5f, -3.7f, x, y)) cv.fillTriangle(x - 10, y - 5, x - 10, y + 5, x, y, C_CYAN);
    if (toScreen(clampf(hi.comX, -4.5f, 4.5f), -0.5f, -3.7f, x, y)) cv.fillCircle(x - 14, y, 4, C_RED);
  }
  benchEnd();
}

// The flat table (2D): the floor you build on, from straight above, the nose at the top. The floors below it are pale.
// A corner at the top right of a square: there is a part on a floor above.
// hang: something that hangs under the plane is in your hand: then floor 1 is pale, and what hangs is bright.
void drawFlat(bool hang) {
  const int w = GW * FT_S + 1, h = GH * FT_S + 1;
  const bool blink = (millis() / 250) % 2;
  const int now = hang ? -1 : curF;  // the layer you build on: -1 = what hangs under floor 1
  auto layer = [&](int i) { return isUnder(pl.typ[i]) ? -1 : (int)pl.flr[i]; };
  auto sqX = [&](int i) { return FT_X + pl.col[i] * FT_S; };
  auto sqY = [&](int i) { return FT_Y + pl.row[i] * FT_S; };
  cv.fillRect(FT_X, FT_Y, w, h, C_FLOOR);
  // the pale floors: drawn as always, then every second line is wiped out again
  const int pale = hang ? 1 : curF;  // how many floors are pale
  for (int l = 0; l < pale; l++)
    for (int i = 0; i < pl.n; i++)
      if (layer(i) == l) {
        cv.fillRect(sqX(i), sqY(i), FT_S, FT_S, C_FLOOR);
        partIcon(pl.typ[i], sqX(i) + 1, sqY(i) + 1, FT_S - 1, SLOT_COL[slot]);
      }
  if (pale)
    for (int y = 0; y < h; y += 2) cv.drawFastHLine(FT_X, FT_Y + y, w, C_FLOOR);
  // the parts of this floor, and on floor 1 also what hangs under them
  for (int l = now; l >= (now == 0 ? -1 : now); l--)
    for (int i = 0; i < pl.n; i++)
      if (layer(i) == l) {
        if (l == now) cv.fillRect(sqX(i), sqY(i), FT_S, FT_S, C_FLOOR);
        partIcon(pl.typ[i], sqX(i) + 1, sqY(i) + 1, FT_S - 1, SLOT_COL[slot]);
      }
  for (int c = 0; c <= GW; c++) cv.drawFastVLine(FT_X + c * FT_S, FT_Y, h, C_LINE);
  for (int r = 0; r <= GH; r++) cv.drawFastHLine(FT_X, FT_Y + r * FT_S, w, C_LINE);
  // the marks: a corner for a part above, a red cross or a red corner for a part that is not joined to the cockpit
  for (int pass = 0; pass < 2; pass++)  // (the red ones last, so that a white corner never hides one)
    for (int i = 0; i < pl.n; i++) {
      bool dead = !pl.alive[i];
      if (dead != (pass == 1) || (dead && !blink)) continue;
      int l = layer(i), x = sqX(i) + 1, y = sqY(i) + 1, e = FT_S - 2;
      uint16_t col = dead ? C_RED : C_WHITE;
      if (l == now || (now == 0 && l == -1)) {
        if (!dead) continue;
        for (int k = -2; k <= 2; k++) {  // with a black edge: the plane may be red too
          uint16_t kc = abs(k) == 2 ? C_BLACK : col;
          int a = max(0, k), b = max(0, -k);
          cv.drawLine(x + a, y + b, x + e - b, y + e - a, kc);
          cv.drawLine(x + e - a, y + b, x + b, y + e - a, kc);
        }
      } else if (l > now && (l >= pale || dead)) {  // above (the black edge: wings are white)
        cv.fillTriangle(x + e - 8, y, x + e, y, x + e, y + 8, C_BLACK);
        cv.fillTriangle(x + e - 5, y, x + e, y, x + e, y + 5, col);
      } else if (dead) {  // below
        cv.fillTriangle(x, y + e - 8, x, y + e, x + 8, y + e, C_BLACK);
        cv.fillTriangle(x, y + e - 5, x, y + e, x + 5, y + e, col);
      }
    }
  // the cursor, and the square on the other side (BOTH SIDES)
  int mc = GW - 1 - curC, cy = FT_Y + curR * FT_S;
  if (mirror && mc != curC) cv.drawRect(FT_X + mc * FT_S, cy, FT_S + 1, FT_S + 1, C_GREY);
  uint16_t cc = (frameNo / 4) % 2 ? C_YELLOW : C_WHITE;
  cv.drawRect(FT_X + curC * FT_S, cy, FT_S + 1, FT_S + 1, cc);
  cv.drawRect(FT_X + curC * FT_S + 1, cy + 1, FT_S - 1, FT_S - 1, cc);
  // along the left side: the nose, where the weight is (red dot) and where the lift is (blue arrow)
  cv.fillTriangle(6, FT_Y + 10, 18, FT_Y + 10, 12, FT_Y, C_GREY);
  text("NOSE", 12, FT_Y + 13, &fonts::Font0, C_GREY);
  if (pl.cock >= 0 && pl.area > 0) {
    auto at = [&](float m) { return constrain(FT_Y + (int)((4.5f - m) * FT_S), FT_Y + 27, FT_Y + h - 18); };
    int yl = at(hi.liftX);
    cv.fillTriangle(13, yl - 5, 13, yl + 5, 23, yl, C_CYAN);
    cv.fillCircle(7, at(hi.comX), 4, C_RED);
  }
}

void drawHangar() {
  char s[64], nm[24];
  cv.fillRect(0, 0, W, H, C_BLACK);
  paint = SLOT_COL[slot];
  planeName(slot, nm, sizeof(nm));
  snprintf(s, sizeof(s), "HANGAR  plane %d of %d: %s", slot + 1, N_SLOTS, nm);
  text(s, 4, 4, &fonts::Font0, SLOT_COL[slot], textdatum_t::top_left);
  snprintf(s, sizeof(s), "$%d", money);
  text(s, 316, 4, &fonts::Font0, C_YELLOW, textdatum_t::top_right);

  bool hang = isUnder(curPart);
  if (flat) drawFlat(hang);
  else drawTable(hang);
  cv.fillRoundRect(2, HG_Y + HG_H - 13, 18, 12, 3, C_DARK);  // which of the two it is
  text(flat ? "2D" : "3D", 11, HG_Y + HG_H - 11, &fonts::Font0, C_YELLOW);

  // on the right: the part in your hand, the numbers of the plane, and what is wrong with it
  const int px = 172;
  const PartInfo& part = PARTS[curPart];
  cv.fillRect(px, HG_Y, 24, 24, C_FLOOR);
  partIcon(curPart, px + 2, HG_Y + 2, 20, SLOT_COL[slot]);
  text(part.name, px + 30, HG_Y, &fonts::Font2, C_WHITE, textdatum_t::top_left);
  snprintf(s, sizeof(s), "%d/%d left %d kg", owned[curPart] - countIn(slot, curPart), owned[curPart], (int)part.kg);
  text(s, px + 30, HG_Y + 16, &fonts::Font0, C_GREY, textdatum_t::top_left);
  cv.drawFastHLine(px, HG_Y + 29, 144, C_DARK);
  int y = HG_Y + 34;
  auto row = [&](const char* name, const char* val) {
    text(name, px, y, &fonts::Font0, C_GREY, textdatum_t::top_left);
    text(val, px + 144, y, &fonts::Font0, C_WHITE, textdatum_t::top_right);
    y += 11;
  };
  uint8_t here = designs[slot][((hang ? 1 : layerOf(curF)) * GH + curR) * GW + curC];
  if (hang) snprintf(s, sizeof(s), "HANGS UNDER FLOOR 1");
  else snprintf(s, sizeof(s), "FLOOR %d of %d", curF + 1, FLOORS);
  text(s, px, y, &fonts::Font0, C_YELLOW, textdatum_t::top_left);
  y += 11;
  row("HERE", here ? PARTS[here].name : "-");
  snprintf(s, sizeof(s), "%d kg", (int)(hi.kg + 0.5f));
  row("WEIGHT", s);
  if (hi.slowest < 500) snprintf(s, sizeof(s), "%d km/h", (int)(hi.slowest * 3.6f + 0.5f));
  else snprintf(s, sizeof(s), "-");
  row("SLOWEST", s);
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

  // along the bottom: the kinds of parts you own. There are more than fit: the row moves along
  int kinds = 0, at = 0;
  for (int t = 1; t < N_PARTS; t++) {
    if (t == curPart) at = kinds;
    if (owned[t]) kinds++;
  }
  const int show = 18;
  int first = constrain(at - show / 2, 0, max(0, kinds - show)), k = 0;
  for (int t = 1; t < N_PARTS; t++) {
    if (owned[t] == 0) continue;
    int i = k++ - first;
    if (i < 0 || i >= show) continue;
    int ix = 17 + i * 16;
    cv.fillRect(ix, 201, 15, 15, C_FLOOR);
    partIcon(t, ix, 201, 15, SLOT_COL[slot]);
    if (t == curPart) {
      cv.drawRect(ix - 1, 200, 17, 17, C_YELLOW);
      cv.drawRect(ix - 2, 199, 19, 19, C_YELLOW);
    }
  }
  if (first > 0) cv.fillTriangle(10, 203, 10, 213, 4, 208, C_YELLOW);
  if (first + show < kinds) cv.fillTriangle(309, 203, 309, 213, 315, 208, C_YELLOW);
  // (SELECT does two things: the two take turns)
  if (pad::present) hints("B: PART, HOLD", "A: PUT", (int)(screenT / 3) % 2 == 0 ? "SELECT: FLOOR" : flat ? "HOLD SEL: 3D" : "HOLD SEL: 2D");
  else hints("A: SQUARE", "B: PUT / MENU", "C: PART");
}

// one line about every part
static const char* const PART_HELP[] = {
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
  "A propeller that pushes from the back. Nothing may stand behind it.",
  "Half the push of a propeller at half the weight. For tiny planes.",
  "A thin little jet: light, cheap and not so thirsty. Nothing may stand behind it.",
  "Twice the push of a rocket, for 5 seconds. A + B fires it. Is your plane strong enough?",
  "Folds away in the air: less drag. YOU work it: START (no gamepad: B). Out before you land!",
  "Rolls on grass nearly as well as on a runway, and takes hard landings.",
  "A float with folding wheels: wheels out for a runway, in for the water. START moves them.",
  "Lifts the same upside down, and it is strong. For loops and rolls.",
  "A bigger tail plane: holds and steers heavy planes.",
  "Put it at the very front: the wind slips round it.",
  "Draws a smoke line in the sky when the gas is more than half.",
  "A cockpit with an autopilot: folding wheels come out and go in all by themselves.",
};
static_assert(sizeof(PART_HELP) / sizeof(PART_HELP[0]) == N_PARTS, "a help line for every part");

// ---------- every kind of part on one screen ----------
const int PK_COLS = 8, PK_W = 39, PK_H = 29;
int pickSel = 0;  // part number - 1

void openPick() {
  screen = S_PICK;
  screenT = 0;
  pickSel = curPart - 1;
  beep(600, 30);
}

void pickLoop() {
  const int n = N_PARTS - 1;
  int rows = (n + PK_COLS - 1) / PK_COLS;
  if (rep(pad::Left) || rep(M5.BtnA)) { pickSel = (pickSel + n - 1) % n; beep(600, 15); }
  if (rep(pad::Right) || rep(M5.BtnC)) { pickSel = (pickSel + 1) % n; beep(600, 15); }
  if (rep(pad::Up)) { do pickSel = (pickSel + (rows - 1) * PK_COLS) % (rows * PK_COLS); while (pickSel >= n); beep(600, 15); }
  if (rep(pad::Down)) { do pickSel = (pickSel + PK_COLS) % (rows * PK_COLS); while (pickSel >= n); beep(600, 15); }
  uint8_t t = pickSel + 1;
  if (kBack()) { openHangar(); return; }
  if (okPressed()) {
    if (owned[t]) {
      curPart = t;
      beep(800, 30);
      lg::add("catlane pick %s", PARTS[t].name);
      openHangar();
      return;
    }
    say("You have none. The shop sells it.", C_RED, 200);
  }
  char s[48];
  cv.fillRect(0, 0, W, H, C_BLACK);
  for (int i = 0; i < n; i++) {
    int x = 4 + i % PK_COLS * PK_W, y = 3 + i / PK_COLS * PK_H;
    uint8_t p = i + 1;
    cv.fillRect(x, y, PK_W - 3, PK_H - 3, owned[p] ? C_FLOOR : C_DARK);
    partIcon(p, x + 1, y + 2, 22, SLOT_COL[slot]);
    if (owned[p]) snprintf(s, sizeof(s), "%d", owned[p] - countIn(slot, p));
    else snprintf(s, sizeof(s), "$");
    text(s, x + PK_W - 5, y + 16, &fonts::Font0, owned[p] ? C_WHITE : C_YELLOW, textdatum_t::top_right);
    if (i == pickSel) {
      cv.drawRect(x - 1, y - 1, PK_W - 1, PK_H - 1, C_YELLOW);
      cv.drawRect(x - 2, y - 2, PK_W + 1, PK_H + 1, C_YELLOW);
    }
  }
  int y = 3 + rows * PK_H + 2;
  text(PARTS[t].name, 6, y, &fonts::Font2, C_YELLOW, textdatum_t::top_left);
  if (owned[t]) snprintf(s, sizeof(s), "%d left   %d kg", owned[t] - countIn(slot, t), (int)PARTS[t].kg);
  else snprintf(s, sizeof(s), "$%d in the shop   %d kg", PARTS[t].price, (int)PARTS[t].kg);
  text(s, 314, y + 4, &fonts::Font0, C_GREY, textdatum_t::top_right);
  wrapText(PART_HELP[t], 6, y + 18, 51, 10, &fonts::Font0, C_WHITE);
  if (sayT > 0) drawSay(200);
  if (pad::present) hints("B: BACK", "A: TAKE IT", "");
  else hints("<", "TAKE IT", ">");
}

void hangarLoop() {
  if (hangarStale) hangarRefresh();
  bool menu = false;
  if (rep(pad::Up)) curR = (curR + GH - 1) % GH;
  if (rep(pad::Down)) curR = (curR + 1) % GH;
  if (rep(pad::Left)) curC = (curC + GW - 1) % GW;
  if (rep(pad::Right)) curC = (curC + 1) % GW;
  // The key that opened the hangar is still down: it must be let go before keys build
  bool armed = hgArmed;
  if (!pad::A.isPressed() && !pad::B.isPressed() && !pad::Start.isPressed() && !pad::Select.isPressed() && !M5.BtnB.isPressed()) hgArmed = true;
  if (armed) {
    if (pad::B.wasHold()) { openPick(); return; }
    if (pad::B.wasClicked()) { nextPart(1); beep(600, 15); }
    if (pad::Select.wasClicked()) nextFloor();
    if (pad::Select.wasHold() && !pad::Start.isPressed()) switchView();  // (with START it is the way out of the game)
    if (pad::A.wasHold()) clearHere();
    else if (pad::A.wasPressed()) putHere();
    if (pad::Start.wasPressed() && !pad::Select.isPressed()) menu = true;
    if (M5.BtnB.wasHold()) menu = true;
    else if (M5.BtnB.wasClicked()) putHere();
  }
  // without the gamepad: A walks over the squares (and on to the next floor), B puts, C picks the part
  if (rep(M5.BtnA)) {
    curC++;
    if (curC >= GW) {
      curC = 0;
      curR++;
      if (curR >= GH) { curR = 0; if (!isUnder(curPart)) nextFloor(); }
    }
  }
  if (rep(M5.BtnC)) { nextPart(1); beep(600, 15); }
  if (hangarStale) hangarRefresh();  // the picture is drawn from the plane that was just changed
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
  static char mirrorLine[20], clearLine[28], floorLine[24], viewLine[16];
  snprintf(viewLine, sizeof(viewLine), "BUILD IN: %s", flat ? "2D" : "3D");
  snprintf(floorLine, sizeof(floorLine), "BUILD ON FLOOR: %d", curF + 1);
  snprintf(mirrorLine, sizeof(mirrorLine), "BOTH SIDES: %s", mirror ? "ON" : "OFF");
  snprintf(clearLine, sizeof(clearLine), "%s", clearAsk ? "SURE? PRESS AGAIN" : "EMPTY THIS PLANE");
  const char* items[] = {"TEST FLIGHT", "MISSIONS", "NEXT PLANE", mirrorLine, "LOOK AT IT", clearLine, "LEAVE THE HANGAR",
                         floorLine, viewLine, "ALL PARTS", "BACK TO BUILDING"};
  const int n = 11;
  int was = hmSel;
  bool sure = surePick();
  int pick = listKeys(hmSel, n);
  if (hmSel != was) clearAsk = false;
  if (pick == -2 || pick == 10) { openHangar(); return; }
  else if (pick == 7) nextFloor();
  else if (pick == 8) { if (sure) switchView(); }
  else if (pick == 9) { openPick(); return; }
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
  panel(70, 6, 180, n * 18 + 12);
  drawList(items, n, hmSel, 78, 12, 164, 18);
}

// ---------- the shop ----------
int shopTab = 0;            // 0 = planes, 1 = parts, 2 = sell
const int SHOP_TABS = 3;
int shopSel[SHOP_TABS] = {0, 0, 0}, shopTop = 0;
bool shopStale = true;
float shopKg = 0, shopSlow = 0, shopClimb = 0, shopFuel = 0;
uint8_t shopDesign[CELLS];
uint8_t buyable[N_PARTS];
int nBuyable = 0;
uint8_t sellable[N_PARTS];  // the kinds of parts you own and that have a price
int nSellable = 0;
uint8_t starter[N_PARTS];   // the parts of the first plane: they cannot be sold (see loadAll(): a KITTEN is always given back)

int sellPrice(uint8_t t) { return PARTS[t].price / 2; }

void listSellable() {
  nSellable = 0;
  for (int t = 1; t < N_PARTS; t++)
    if (PARTS[t].price > 0 && owned[t] > 0) sellable[nSellable++] = t;
}

// how many of a part are needed: by the plane in the hangar that uses the most of them, or for the KITTEN
int partsNeeded(uint8_t t) {
  int most = starter[t];
  for (int s = 0; s < N_SLOTS; s++) most = max(most, countIn(s, t));
  return most;
}

void sellPart(uint8_t t) {
  if (owned[t] == 0) { say("None left", C_RED, 200); return; }
  if (owned[t] <= starter[t]) { say("The KITTEN's parts are not for sale", C_RED, 200); return; }
  if (owned[t] <= partsNeeded(t)) { say("A plane in the hangar uses it: take it off first", C_RED, 200); return; }
  owned[t]--;
  money += sellPrice(t);
  saveProgress();
  say("Sold!", C_GREEN);
  beep(1047, 80);
  lg::add("catlane sell part %s money=%d", PARTS[t].name, money);
  // (the line stays until the page is opened again: else one press too many would sell the next kind)
}

void openShop() {
  screen = S_SHOP;
  screenT = 0;
  shopStale = true;
  nBuyable = 0;
  for (int t = 1; t < N_PARTS; t++)
    if (PARTS[t].price > 0) buyable[nBuyable++] = t;
  parseDesign(PLANES[0].design, shopDesign);
  memset(starter, 0, sizeof(starter));
  for (int k = 0; k < CELLS; k++) starter[shopDesign[k]]++;
  listSellable();
}

int shopCount() { return shopTab == 0 ? N_PLANES : shopTab == 1 ? nBuyable : nSellable; }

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
  static const char* const tabs[SHOP_TABS] = {"PLANES", "PARTS", "SELL"};
  for (int t = 0; t < SHOP_TABS; t++) {
    bool on = t == shopTab;
    cv.fillRoundRect(50 + t * 62, 2, 58, 16, 5, on ? C_YELLOW : C_DARK);
    text(tabs[t], 79 + t * 62, 6, &fonts::Font0, on ? C_BLACK : C_WHITE);
  }
  snprintf(s, sizeof(s), "$%d", money);
  text(s, 316, 2, &fonts::Font2, C_YELLOW, textdatum_t::top_right);

  // the list on the left. Under the things to buy: the other list, and the way out
  int count = shopCount(), n = count + 2, cur = shopSel[shopTab];
  const int rows = 10, lh = 18, y0 = 24;
  if (cur < shopTop) shopTop = cur;
  if (cur >= shopTop + rows) shopTop = cur - rows + 1;
  for (int k = 0; k < rows && shopTop + k < n; k++) {
    int i = shopTop + k, y = y0 + k * lh;
    bool on = i == cur;
    if (on) cv.fillRoundRect(2, y, 158, lh - 2, 5, C_YELLOW);
    uint16_t col = on ? C_BLACK : C_WHITE;
    if (i >= count) {
      text(i > count ? "LEAVE THE SHOP" : shopTab == 0 ? "SEE THE PARTS" : shopTab == 1 ? "SELL PARTS" : "SEE THE PLANES", 81, y, &fonts::Font2, on ? C_BLACK : C_CYAN);
      continue;
    }
    if (shopTab == 0) {
      text(PLANES[i].name, 6, y, &fonts::Font2, col, textdatum_t::top_left);
      snprintf(s, sizeof(s), "$%d", PLANES[i].price);
    } else {
      uint8_t t = shopTab == 1 ? buyable[i] : sellable[i];
      cv.fillRect(4, y + 1, 14, 14, C_FLOOR);
      partIcon(t, 4, y + 1, 14, SLOT_COL[0]);
      text(PARTS[t].name, 22, y, &fonts::Font2, col, textdatum_t::top_left);
      snprintf(s, sizeof(s), shopTab == 1 ? "$%d" : "+$%d", shopTab == 1 ? (int)PARTS[t].price : sellPrice(t));
    }
    text(s, 157, y + 4, &fonts::Font0, on ? C_BLACK : C_YELLOW, textdatum_t::top_right);
  }

  // on the right: the thing the cursor is on
  const int px = 166;
  if (cur < count && shopTab == 0) {
    const ShopPlane& sp = PLANES[cur];
    cv.fillRect(px, 24, 74, 92, C_FLOOR);  // (pl is this plane: shopLoop() built it)
    paint = SLOT_COL[cur % N_SLOTS];
    bench(pl, px, 24, 74, 92, 8.0f, screenT * 0.7f, -1, false);
    benchEnd();
    int y = 26;
    auto row = [&](const char* v) {
      text(v, px + 78, y, &fonts::Font0, C_WHITE, textdatum_t::top_left);
      y += 12;
    };
    snprintf(s, sizeof(s), "%d kg", (int)(shopKg + 0.5f));
    row(s);
    snprintf(s, sizeof(s), "min %d km/h", (int)(shopSlow * 3.6f + 0.5f));
    row(s);
    if (pl.nEngines > 0) snprintf(s, sizeof(s), "up %.1f m/s", shopClimb);
    else snprintf(s, sizeof(s), "no engine");
    row(s);
    snprintf(s, sizeof(s), "fuel %d kg", (int)shopFuel);
    row(s);
    y = wrapText(sp.blurb, px, 122, 25, 10, &fonts::Font0, C_WHITE);
    wrapText("You get the plane, and all its parts to build with.", px, y + 4, 25, 10, &fonts::Font0, C_GREY);
  } else if (cur < count) {
    uint8_t t = shopTab == 1 ? buyable[cur] : sellable[cur];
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
    int y = wrapText(PART_HELP[t], px, 78, 25, 10, &fonts::Font0, C_WHITE) + 6;
    if (shopTab == 2) {
      int spare = max(0, (int)owned[t] - partsNeeded(t));
      snprintf(s, sizeof(s), "You can sell %d.", spare);
      text(s, px, y, &fonts::Font0, spare ? C_GREEN : C_ORANGE, textdatum_t::top_left);
      wrapText("The shop pays half the price. Parts your planes need stay.", px, y + 14, 25, 10, &fonts::Font0, C_GREY);
    }
  }
  if (sayT > 0) drawSay(200);
  if (pad::present) hints("< > OTHER LIST", shopTab == 2 ? "A: SELL" : "A: BUY", "B: LEAVE");
  else hints("UP", shopTab == 2 ? "SELL" : "BUY", "DOWN");
}

void shopLoop() {
  int count = shopCount();
  int was = shopSel[shopTab];
  int turn = kRight() ? 1 : kLeft() ? SHOP_TABS - 1 : 0;
  if (turn) {
    shopTab = (shopTab + turn) % SHOP_TABS;
    listSellable();
    shopTop = 0;
    shopStale = true;
    beep(600, 15);
    count = shopCount();
    if (shopSel[shopTab] > count + 1) shopSel[shopTab] = 0;
    was = shopSel[shopTab];
  }
  bool sure = surePick();  // START is half of SELECT + START: on the way out of the game it must not buy
  int pick = listKeys(shopSel[shopTab], count + 2);
  if (pick >= 0 && pick < count && !sure) pick = -1;
  if (shopSel[shopTab] != was) shopStale = true;
  if (pick == -2 || pick == count + 1) {
    saveProgress();
    openHome();
    return;
  }
  if (pick == count) {
    shopTab = (shopTab + 1) % SHOP_TABS;
    listSellable();
    if (shopSel[shopTab] > shopCount() + 1) shopSel[shopTab] = 0;
    shopTop = 0;
    shopStale = true;
  } else if (pick >= 0) {
    if (shopTab == 0) buyPlane(pick);
    else if (shopTab == 1) buyPart(buyable[pick]);
    else sellPart(sellable[pick]);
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
