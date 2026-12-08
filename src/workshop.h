// JUNK JALOPY - the workshop: you build every part yourself, out of small pieces.
// This file is included inside namespace jalopy.
//
// Every part type (Block, Wheel, Engine, Jet, ...) has its own 7 x 3 bench. The first
// piece of every part is its frame (casing, hub, mast, ...). The other pieces do the
// work, but only when they touch a frame piece. More working pieces = more power;
// every piece you place adds weight and cost.
//
// The Sub tank, the Hover fan and the Track are made of five or six different pieces.
//
// A part on a vehicle is always the one you designed here. Every part except the
// Engine and the Jet comes ready-made (you can still change it). Those two benches
// start empty: you cannot put an engine or a jet on a vehicle, or drive with one,
// before you have built it.

enum : uint8_t { L_PLATE, L_PISTON, L_FUNNEL, L_BLADES, L_FIRE, L_NOZZLE, L_DISC, L_SHEET, L_TANK, L_MOTOR };

struct Piece {
  const char* name;
  uint8_t look;
  uint16_t col;
  float mass;
  uint8_t cost;
  float need;  // working pieces needed for 100% power (0 = does not count towards power)
};
struct Recipe {
  uint8_t n;            // number of pieces; piece 0 is the frame
  Piece p[6];
  const char* rows[3];  // the ready-made design: '.' = empty, '1' = frame, '2' = next piece, ...
};

const int BW = 7, BH = 3;  // size of the bench
static const uint16_t K_STEELC = rgb(176, 182, 196), K_WOODC = rgb(214, 160, 90), K_TYRE = rgb(50, 50, 60);

static const Recipe RECIPES[N_PTYPES] = {
  {0, {}, {"", "", ""}},
  // Block: only planks. Five planks make the normal block.
  {1, {{"Plank", L_PLATE, K_WOODC, 0.2f, 2, 5}}, {".......", ".11111.", "......."}},
  // Wheel: more tyres grip better
  {2, {{"Hub", L_PLATE, K_STEELC, 0.3f, 5, 0}, {"Tyre", L_DISC, K_TYRE, 0.5f, 10, 1}},
   {".......", "..12...", "......."}},
  // Engine: two pistons give 100% power. (Its ready-made design is not used: you build it.)
  {2, {{"Casing", L_PLATE, K_STEELC, 0.3f, 4, 0}, {"Piston", L_PISTON, rgb(220, 60, 50), 0.5f, 14, 2}},
   {".......", ".12121.", "......."}},
  // Sail
  {2, {{"Mast", L_PLATE, K_WOODC, 0.2f, 4, 0}, {"Cloth", L_SHEET, rgb(255, 250, 225), 0.1f, 7, 3}},
   {"...2...", "..21...", "...2..."}},
  // Float: the air tanks carry the weight
  {2, {{"Shell", L_PLATE, rgb(240, 130, 30), 0.2f, 5, 0}, {"Air tank", L_TANK, rgb(150, 220, 255), 0.1f, 5, 2}},
   {".......", ".2112..", "......."}},
  // Wing
  {2, {{"Spar", L_PLATE, K_STEELC, 0.2f, 6, 0}, {"Skin", L_SHEET, rgb(150, 190, 240), 0.1f, 8, 3}},
   {"...2...", "..212..", "......."}},
  // Balloon
  {2, {{"String", L_PLATE, C_WHITE, 0.1f, 5, 0}, {"Gas bag", L_TANK, rgb(230, 50, 90), 0.05f, 10, 2}},
   {".......", "..212..", "......."}},
  // Rocket: nozzles push, fuel tanks make it burn longer
  {3, {{"Tube", L_PLATE, rgb(232, 236, 244), 0.2f, 5, 0}, {"Fuel tank", L_TANK, C_ORANGE, 0.3f, 10, 0},
       {"Nozzle", L_NOZZLE, C_RED, 0.2f, 10, 1}},
   {"...2...", "..312..", "......."}},
  // Propeller: one motor turns two blades
  {3, {{"Hub", L_PLATE, K_STEELC, 0.2f, 6, 0}, {"Motor", L_MOTOR, rgb(200, 50, 50), 0.4f, 16, 1},
       {"Blade", L_BLADES, rgb(250, 210, 60), 0.1f, 4, 2}},
   {"...3...", "..21...", "...3..."}},
  // E-Wheel: a tyre and a motor
  {3, {{"Hub", L_PLATE, K_STEELC, 0.2f, 5, 0}, {"Tyre", L_DISC, K_TYRE, 0.4f, 10, 1},
       {"Motor", L_MOTOR, rgb(60, 120, 230), 0.4f, 15, 1}},
   {".......", "..312..", "......."}},
  // Rotor: one motor turns two blades
  {3, {{"Mast", L_PLATE, K_STEELC, 0.2f, 7, 0}, {"Motor", L_MOTOR, rgb(200, 50, 50), 0.4f, 20, 1},
       {"Blade", L_BLADES, rgb(250, 210, 60), 0.1f, 4, 2}},
   {"..313..", "...2...", "......."}},
  // Jet: compressor + combustor + turbine are one stage; an intake and an exhaust feed two stages
  {6, {{"Casing", L_PLATE, K_STEELC, 0.15f, 6, 0}, {"Intake", L_FUNNEL, rgb(150, 190, 240), 0.15f, 6, 0.5f},
       {"Compressor", L_BLADES, rgb(90, 160, 255), 0.15f, 6, 1}, {"Combustor", L_FIRE, C_ORANGE, 0.15f, 6, 1},
       {"Turbine", L_BLADES, rgb(250, 210, 60), 0.15f, 6, 1}, {"Exhaust", L_NOZZLE, K_STEELC, 0.15f, 6, 0.5f}},
   {".11111.", ".65432.", "......."}},
  // Paddle wheel
  {2, {{"Hub", L_PLATE, rgb(40, 90, 160), 0.3f, 5, 0}, {"Paddle", L_SHEET, C_WHITE, 0.2f, 5, 3}},
   {"...2...", "..212..", "......."}},
  // Gyro
  {2, {{"Frame", L_PLATE, rgb(110, 116, 130), 0.2f, 10, 0}, {"Flywheel", L_DISC, rgb(250, 210, 60), 0.3f, 20, 1}},
   {".......", "..12...", "......."}},
  // Sub tank: ballast tanks take it down, the pump fills them, the air tank brings it back up,
  // the fin keeps it level and the periscope shows the way
  {6, {{"Hull", L_PLATE, rgb(250, 210, 50), 0.15f, 4, 0}, {"Ballast", L_TANK, rgb(60, 110, 200), 0.15f, 5, 2},
       {"Pump", L_MOTOR, rgb(200, 50, 50), 0.2f, 8, 1}, {"Air tank", L_TANK, rgb(150, 220, 255), 0.05f, 4, 1},
       {"Fin", L_SHEET, rgb(250, 160, 40), 0.05f, 3, 1}, {"Periscope", L_FUNNEL, K_STEELC, 0.05f, 3, 1}},
   {"..624..", ".51113.", "...2..."}},
  // Hover fan: a motor and a battery turn two fans, the duct sends the air down, the skirts keep it in
  {6, {{"Deck", L_PLATE, rgb(230, 90, 40), 0.1f, 3, 0}, {"Skirt", L_SHEET, rgb(70, 70, 80), 0.05f, 2, 2},
       {"Fan", L_BLADES, rgb(250, 210, 60), 0.1f, 4, 2}, {"Motor", L_MOTOR, rgb(60, 120, 230), 0.2f, 8, 1},
       {"Air duct", L_FUNNEL, rgb(150, 190, 240), 0.05f, 3, 1}, {"Battery", L_TANK, rgb(60, 220, 90), 0.15f, 6, 1}},
   {"..353..", ".41116.", "..2.2.."}},
  // Track: the cog drives two treads, the roller carries them, the spring keeps them tight
  {5, {{"Frame", L_PLATE, rgb(90, 140, 70), 0.15f, 3, 0}, {"Tread", L_DISC, K_TYRE, 0.3f, 4, 2},
       {"Cog", L_DISC, rgb(250, 210, 60), 0.15f, 4, 1}, {"Roller", L_DISC, K_STEELC, 0.15f, 3, 1},
       {"Spring", L_PISTON, rgb(220, 60, 50), 0.15f, 3, 1}},
   {"..2.2..", ".31114.", "...5..."}},
  // The four engines of a space ship: a burner and a nozzle. More of both = more push.
  {3, {{"Casing", L_PLATE, K_STEELC, 0.2f, 5, 0}, {"Burner", L_FIRE, C_ORANGE, 0.4f, 12, 1},
       {"Nozzle", L_NOZZLE, rgb(90, 160, 255), 0.2f, 8, 1}},
   {".......", "..312..", "......."}},
  {3, {{"Casing", L_PLATE, K_STEELC, 0.2f, 5, 0}, {"Burner", L_FIRE, C_ORANGE, 0.4f, 12, 1},
       {"Nozzle", L_NOZZLE, rgb(90, 160, 255), 0.2f, 8, 1}},
   {".......", "..312..", "......."}},
  {3, {{"Casing", L_PLATE, K_STEELC, 0.2f, 5, 0}, {"Burner", L_FIRE, C_ORANGE, 0.4f, 12, 1},
       {"Nozzle", L_NOZZLE, rgb(90, 160, 255), 0.2f, 8, 1}},
   {".......", "..312..", "......."}},
  {3, {{"Casing", L_PLATE, K_STEELC, 0.2f, 5, 0}, {"Burner", L_FIRE, C_ORANGE, 0.4f, 12, 1},
       {"Nozzle", L_NOZZLE, rgb(90, 160, 255), 0.2f, 8, 1}},
   {".......", "..312..", "......."}},
  // Fuel tank: two cells are a full tank
  {2, {{"Shell", L_PLATE, K_STEELC, 0.1f, 3, 0}, {"Fuel cell", L_TANK, C_ORANGE, 0.2f, 6, 2}},
   {".......", "..212..", "......."}},
  // Pump: a motor turns two impellers
  {3, {{"Casing", L_PLATE, rgb(90, 160, 255), 0.1f, 3, 0}, {"Motor", L_MOTOR, rgb(200, 50, 50), 0.1f, 6, 1},
       {"Impeller", L_BLADES, rgb(250, 210, 60), 0.1f, 3, 2}},
   {"...3...", "..21...", "...3..."}},
  // Reactor: the fuel rods get hot, the control rod keeps them calm, the turbine makes the power
  {4, {{"Vessel", L_PLATE, rgb(110, 116, 130), 0.2f, 6, 0}, {"Fuel rod", L_PISTON, rgb(90, 255, 90), 0.1f, 6, 2},
       {"Control rod", L_PISTON, rgb(220, 60, 50), 0.1f, 4, 1}, {"Turbine", L_BLADES, rgb(250, 210, 60), 0.3f, 8, 1}},
   {"...2...", "..314..", "...2..."}},
  // Cooler: fins give the heat away
  {2, {{"Pipe", L_PLATE, rgb(90, 160, 255), 0.1f, 2, 0}, {"Fin", L_SHEET, rgb(190, 235, 255), 0.1f, 4, 2}},
   {".......", "..212..", "......."}},
  // Armor: steel plates on a frame
  {2, {{"Frame", L_PLATE, rgb(90, 96, 116), 0.1f, 4, 0}, {"Steel plate", L_SHEET, K_STEELC, 0.3f, 8, 2}},
   {".......", "..212..", "......."}},
  // Shield: two coils feed the dish
  {3, {{"Base", L_PLATE, rgb(110, 116, 130), 0.1f, 5, 0}, {"Coil", L_MOTOR, rgb(190, 60, 255), 0.2f, 10, 2},
       {"Dish", L_FUNNEL, rgb(60, 220, 255), 0.1f, 10, 1}},
   {"...2...", "...13..", "...2..."}},
  // Turret: a barrel, and a motor that turns it. More of both = it shoots faster.
  {3, {{"Base", L_PLATE, rgb(104, 112, 140), 0.2f, 6, 0}, {"Barrel", L_PISTON, rgb(255, 90, 40), 0.2f, 12, 1},
       {"Motor", L_MOTOR, rgb(250, 180, 50), 0.2f, 12, 1}},
   {".......", "..312..", "......."}},
  // Fix bot: a battery and two arms
  {3, {{"Body", L_PLATE, rgb(50, 190, 110), 0.1f, 5, 0}, {"Battery", L_TANK, rgb(120, 255, 150), 0.2f, 10, 1},
       {"Arm", L_PISTON, K_STEELC, 0.1f, 5, 2}},
   {"...2...", "..313..", "......."}},
  // Solar panel: two cells
  {2, {{"Frame", L_PLATE, K_STEELC, 0.1f, 4, 0}, {"Sun cell", L_SHEET, rgb(60, 130, 255), 0.1f, 8, 2}},
   {".......", "..212..", "......."}},
};

uint8_t designs[N_PTYPES][BH][BW];  // 0 = empty, 1 = frame, 2.. = the other pieces
int wsPart = P_ENGINE;              // which part is on the bench
int wsX = 0, wsY = 1;
bool wsArmed = false;
char wsNote[48];
bool wsBad = false;

// a piece works when it is the frame, or touches a frame piece
bool pieceWorks(int pt, int x, int y) {
  const uint8_t (*g)[BW] = designs[pt];
  if (g[y][x] <= 1) return true;
  return (x > 0 && g[y][x - 1] == 1) || (x < BW - 1 && g[y][x + 1] == 1) || (y > 0 && g[y - 1][x] == 1) ||
         (y < BH - 1 && g[y + 1][x] == 1);
}

// Works out power, weight and cost of one design and puts them into the parts list.
// Also writes the line of advice for the workshop screen.
void calcDesign(int pt) {
  const Recipe& r = RECIPES[pt];
  int all[7] = {0}, ok[7] = {0};
  float mass = 0;
  int cost = 0;
  for (int y = 0; y < BH; y++)
    for (int x = 0; x < BW; x++) {
      int c = designs[pt][y][x];
      if (!c) continue;
      all[c]++;
      if (pieceWorks(pt, x, y)) ok[c]++;
      mass += r.p[c - 1].mass;
      cost += r.p[c - 1].cost;
    }
  float mul = 1e9f;
  int weak = -1, bare = -1, missing = -1;
  for (int k = 0; k < r.n; k++) {
    if (ok[k + 1] < all[k + 1] && bare < 0) bare = k;
    if (r.p[k].need <= 0) continue;
    if (all[k + 1] == 0 && missing < 0) missing = k;
    float m = ok[k + 1] / r.p[k].need;
    if (m < mul) { mul = m; weak = k; }
  }
  if (mul > 1e8f) mul = all[1] ? 1 : 0;
  pMul[pt] = mul;
  PARTS[pt].mass = max(0.1f, mass);
  PARTS[pt].cost = cost;
  if (pt == P_ENGINE) engineF = 1100.0f * mul;
  if (pt == P_JET) jetF = 1200.0f * mul;
  if (pt == P_FLOAT) PARTS[pt].buoy = 4.0f * mul;
  if (pt == P_BLOCK) PARTS[pt].buoy = 0.7f * mul;
  if (pt == P_SUB) subBuoy = 6.0f * mul;
  if (pt == P_ROCKET) rocketFuel = 1.5f * ok[2];

  wsBad = true;
  partOk[pt] = false;
  if (cost == 0) snprintf(wsNote, sizeof(wsNote), "Not built yet. Start with a %s (tap B)", r.p[0].name);
  else if (all[1] == 0) snprintf(wsNote, sizeof(wsNote), "It needs a %s to hold it together", r.p[0].name);
  else if (missing >= 0) snprintf(wsNote, sizeof(wsNote), "It needs a %s to work", r.p[missing].name);
  else if (bare >= 0) snprintf(wsNote, sizeof(wsNote), "A %s must touch a %s", r.p[bare].name, r.p[0].name);
  else if (pt == P_ROCKET && ok[2] == 0) snprintf(wsNote, sizeof(wsNote), "No Fuel tank: it will not burn!");
  else {
    wsBad = false;
    partOk[pt] = true;  // it can go on a vehicle now
    if (weak >= 0 && r.n > 2) snprintf(wsNote, sizeof(wsNote), "Works! For more power add: %s", r.p[weak].name);
    else snprintf(wsNote, sizeof(wsNote), "Works! More pieces = stronger, heavier");
  }
}

// the design a bench starts with: ready-made for every part, empty for the Engine and the Jet
void defaultDesign(int pt) {
  for (int y = 0; y < BH; y++)
    for (int x = 0; x < BW; x++) {
      char c = RECIPES[pt].rows[y][x];
      designs[pt][y][x] = pt != P_ENGINE && pt != P_JET && c >= '1' && c <= '6' ? c - '0' : 0;
    }
}

void saveDesigns() {
  if (noSave) return;
  prefs.putBytes("designs2", designs, sizeof(designs));
}

void loadDesigns() {
  for (int pt = 1; pt < N_PTYPES; pt++) defaultDesign(pt);
  // a save from when there were fewer kinds of part still fits at the start
  size_t dl = prefs.getBytesLength("designs2");
  if (dl > 0 && dl <= sizeof(designs) && dl % sizeof(designs[0]) == 0) prefs.getBytes("designs2", designs, dl);
  if (!prefs.getBool("jetmine", false)) {  // saves from before the jet had to be built: its bench is emptied once
    memset(designs[P_JET], 0, sizeof(designs[P_JET]));
    prefs.putBool("jetmine", true);
  }
  for (int pt = N_PTYPES - 1; pt >= 1; pt--) {
    for (auto& row : designs[pt])
      for (auto& c : row)
        if (c > RECIPES[pt].n) c = 0;
    calcDesign(pt);
  }
}

// from the garage: hold C. Opens the bench of the part under the cursor.
void openWorkshop() {
  int pt = grids[level][curZ][curY][curX];
  for (int p = 1; p < N_PTYPES && !pt; p++)  // empty square: a part that still has to be built...
    if ((L().allowed & PBIT(p)) && !partOk[p]) pt = p;
  for (int p = 1; p < N_PTYPES && !pt; p++)  // ...or else the first part of this level
    if (L().allowed & PBIT(p)) pt = p;
  wsPart = pt;
  wsX = 0; wsY = 1;
  wsArmed = false;
  calcDesign(wsPart);
  state = WORKSHOP; stateT = 0;
  M5.Speaker.tone(700, 60);
}

void updateWorkshop() {
  // gamepad: arrows move, A = next piece, B = the piece before, SELECT = next part,
  // START = save and go back to the garage
  if (M5.BtnA.wasHold() || pad::Select.wasPressed()) {  // on to the next part this level allows
    for (int i = 0; i < N_PTYPES; i++) {
      wsPart = wsPart % (N_PTYPES - 1) + 1;
      if (L().allowed & PBIT(wsPart)) break;
    }
    wsX = 0; wsY = 1;
    calcDesign(wsPart);
    M5.Speaker.tone(700, 60);
    return;
  }
  if (M5.BtnA.wasPressed() || pad::Right.wasPressed()) { wsX = (wsX + 1) % BW; M5.Speaker.tone(600, 15); }
  if (pad::Left.wasPressed()) { wsX = (wsX + BW - 1) % BW; M5.Speaker.tone(600, 15); }
  if (M5.BtnC.wasPressed() || pad::Down.wasPressed()) { wsY = (wsY + 1) % BH; M5.Speaker.tone(560, 15); }
  if (pad::Up.wasPressed()) { wsY = (wsY + BH - 1) % BH; M5.Speaker.tone(560, 15); }
  if (M5.BtnC.wasHold()) {  // back to how the bench started
    defaultDesign(wsPart);
    calcDesign(wsPart);
    M5.Speaker.tone(400, 120);
  }
  if (M5.BtnB.wasPressed()) wsArmed = true;
  if ((wsArmed && M5.BtnB.wasHold()) || pad::Start.wasPressed()) {
    saveDesigns();
    enterBuild(level);
    M5.Speaker.tone(880, 80);
  } else if ((wsArmed && M5.BtnB.wasClicked()) || pad::A.wasPressed() || pad::B.wasPressed()) {
    uint8_t& c = designs[wsPart][wsY][wsX];
    c = (c + (pad::B.wasPressed() ? RECIPES[wsPart].n : 1)) % (RECIPES[wsPart].n + 1);
    calcDesign(wsPart);
    M5.Speaker.tone(c ? 700 + c * 70 : 400, 30);
  }
}

// one piece on the bench, s pixels wide; ok = it is working
void drawPiece(const Piece& pc, int cx, int cy, int s, bool ok, int seed) {
  int h = s / 2 - 1;
  const uint16_t dark = rgb(60, 62, 72), pit = rgb(24, 26, 34);
  uint16_t col = ok ? pc.col : C_GREY;
  if (pc.look == L_PLATE) {  // frame: a riveted plate
    cv.fillRect(cx - h, cy - h, 2 * h, 2 * h, dark);
    cv.fillRect(cx - h + 2, cy - h + 2, 2 * h - 4, 2 * h - 4, pc.col);
    for (int i = 0; i < 4; i++) cv.fillCircle(cx + ((i & 1) ? h - 5 : -h + 5), cy + ((i & 2) ? h - 5 : -h + 5), 1, dark);
    return;
  }
  cv.fillRect(cx - h, cy - h, 2 * h, 2 * h, dark);
  switch (pc.look) {
    case L_PISTON: {  // goes up and down in its cylinder
      int off = ok ? (int)(sinf(stateT * 9 + seed * 2.1f) * (h - 9)) : 0;
      cv.fillRect(cx - h + 3, cy - h + 1, 2 * h - 6, 2 * h - 2, pit);
      cv.fillRect(cx - 2, cy + off, 4, h - off, C_GREY);
      cv.fillRect(cx - h + 4, cy + off - 6, 2 * h - 8, 9, col);
      cv.drawFastHLine(cx - h + 4, cy + off - 3, 2 * h - 8, dark);
      break;
    }
    case L_FUNNEL:  // open to the front
      cv.fillTriangle(cx - h + 2, cy - 4, cx + h - 1, cy - h + 2, cx + h - 1, cy + h - 2, col);
      cv.fillTriangle(cx - h + 2, cy + 4, cx - h + 2, cy - 4, cx + h - 1, cy + h - 2, col);
      cv.fillTriangle(cx - 2, cy, cx + h - 1, cy - h + 7, cx + h - 1, cy + h - 7, pit);
      break;
    case L_BLADES: {  // a row of blades, moving when they work
      int lean = (seed & 1) ? 5 : -5;
      int move = ok ? (int)(stateT * 30) % 8 : 0;
      cv.setClipRect(cx - h + 2, cy - h + 2, 2 * h - 4, 2 * h - 4);
      for (int x = -h - 8 + move; x < h + 8; x += 8) {
        cv.drawLine(cx + x - lean, cy - h + 3, cx + x + lean, cy + h - 3, col);
        cv.drawLine(cx + x - lean + 1, cy - h + 3, cx + x + lean + 1, cy + h - 3, col);
      }
      cv.clearClipRect();
      cv.fillRect(cx - h + 2, cy - 2, 2 * h - 4, 4, C_GREY);
      break;
    }
    case L_FIRE: {
      int r = h - 4 + (ok ? (int)random(3) : 0);
      cv.fillCircle(cx, cy, r, col);
      cv.fillCircle(cx, cy, r / 2, ok ? C_YELLOW : dark);
      break;
    }
    case L_NOZZLE:  // narrow at the back, with a flame when it works
      cv.fillTriangle(cx + h - 2, cy - h + 2, cx + h - 2, cy + h - 2, cx - h + 2, cy - 5, col);
      cv.fillTriangle(cx - h + 2, cy - 5, cx - h + 2, cy + 5, cx + h - 2, cy + h - 2, col);
      cv.fillTriangle(cx + h - 6, cy - 4, cx + h - 6, cy + 4, cx - h + 2, cy, ok ? C_YELLOW : dark);
      break;
    case L_DISC:
      cv.fillCircle(cx, cy, h - 2, col);
      cv.drawCircle(cx, cy, h - 2, C_GREY);
      cv.fillCircle(cx, cy, h / 3, C_GREY);
      break;
    case L_SHEET:
      cv.fillRect(cx - h + 3, cy - h + 3, 2 * h - 6, 2 * h - 6, col);
      cv.drawFastHLine(cx - h + 3, cy - 4, 2 * h - 6, C_GREY);
      cv.drawFastHLine(cx - h + 3, cy + 4, 2 * h - 6, C_GREY);
      break;
    case L_TANK:
      cv.fillRoundRect(cx - h + 3, cy - h + 5, 2 * h - 6, 2 * h - 10, 7, col);
      cv.fillRoundRect(cx - h + 7, cy - h + 8, 2 * h - 16, 3, 1, C_WHITE);
      break;
    case L_MOTOR:
      cv.fillRoundRect(cx - h + 3, cy - h + 4, 2 * h - 6, 2 * h - 8, 4, col);
      for (int i = -1; i <= 1; i++) cv.drawFastVLine(cx + i * 6, cy - h + 6, 2 * h - 12, C_YELLOW);
      cv.fillCircle(cx, cy, 3, C_GREY);
      break;
  }
  if (!ok) {  // not working: a red cross
    cv.drawLine(cx - h + 2, cy - h + 2, cx - h + 10, cy - h + 10, C_RED);
    cv.drawLine(cx - h + 10, cy - h + 2, cx - h + 2, cy - h + 10, C_RED);
    cv.drawRect(cx - h, cy - h, 2 * h, 2 * h, C_RED);
  }
}

void wsBar(int y, const char* label, float f, const char* value, uint16_t col) {
  text(label, 12, y, &fonts::Font2, C_WHITE, textdatum_t::top_left);
  cv.fillRect(84, y + 3, 150, 10, C_BLACK);
  f = f < 0 ? 0 : (f > 1 ? 1 : f);
  cv.fillRect(85, y + 4, (int)(148 * f), 8, col);
  text(value, 308, y, &fonts::Font2, col, textdatum_t::top_right);
}

void drawWorkshop() {
  const int cs = 34, x0 = 160 - BW * cs / 2, y0 = 26;
  const Recipe& r = RECIPES[wsPart];
  char buf[40];
  cv.fillRect(0, 0, W, H, C_GARAGE);
  cv.fillRect(0, 0, W, 22, C_PANEL);
  drawPart(wsPart, 14, 11, 16, 0);
  snprintf(buf, sizeof(buf), "WORKSHOP: %s", PARTS[wsPart].name);
  text(buf, 28, 3, &fonts::Font2, C_YELLOW, textdatum_t::top_left);
  int here = designs[wsPart][wsY][wsX];
  text(here ? r.p[here - 1].name : "empty", 314, 3, &fonts::Font2, C_WHITE, textdatum_t::top_right);

  cv.fillRect(x0, y0, BW * cs, BH * cs, rgb(40, 44, 58));
  for (int y = 0; y < BH; y++)
    for (int x = 0; x < BW; x++) {
      int c = designs[wsPart][y][x];
      if (c) drawPiece(r.p[c - 1], x0 + x * cs + cs / 2, y0 + y * cs + cs / 2, cs, pieceWorks(wsPart, x, y), c + x + y * 3);
    }
  for (int i = 0; i <= BW; i++) cv.drawFastVLine(x0 + i * cs, y0, BH * cs, C_GRID);
  for (int i = 0; i <= BH; i++) cv.drawFastHLine(x0, y0 + i * cs, BW * cs, C_GRID);
  uint16_t cc = (frameNo / 6) % 2 ? C_YELLOW : C_WHITE;
  cv.drawRect(x0 + wsX * cs, y0 + wsY * cs, cs + 1, cs + 1, cc);
  cv.drawRect(x0 + wsX * cs + 1, y0 + wsY * cs + 1, cs - 1, cs - 1, cc);
  text("hold C: start again", x0 + BW * cs, y0 + BH * cs + 2, &fonts::Font0, C_GREY, textdatum_t::top_right);

  cv.fillRoundRect(6, 140, 308, 76, 6, C_PANEL);
  snprintf(buf, sizeof(buf), "%d%%", (int)(pMul[wsPart] * 100 + 0.5f));
  wsBar(143, "POWER", pMul[wsPart] / 4.0f, buf, C_GREEN);
  snprintf(buf, sizeof(buf), "%.1f", PARTS[wsPart].mass);
  wsBar(160, "WEIGHT", PARTS[wsPart].mass / 6.0f, buf, C_ORANGE);
  snprintf(buf, sizeof(buf), "$%d", (int)PARTS[wsPart].cost);
  wsBar(177, "COST", PARTS[wsPart].cost / 200.0f, buf, C_YELLOW);
  text(wsNote, 160, 200, &fonts::Font0, wsBad ? C_RED : C_GREEN);
  if (pad::present) drawHints("SELECT: NEXT", "A / B: PIECE", "START: DONE");
  else drawHints("> (hold: NEXT)", "PIECE(hold:OK)", "MOVE v");
}
