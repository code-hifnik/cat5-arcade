// CAT AI - type a question about the games and the cat answers.
//
// With WiFi and a Claude key (see secrets.example.h) the real Claude AI answers.
// Without them, or when the internet is not there, the offline helper answers from guide.h.
//
// Keyboard: arrows move, A = type the key, B = delete, START = ask.
//           M5 buttons: A = next key, C = next row, B = type the key.
// Answer:   up / down (A / C) scroll, A or START (B) = ask something else.

#include "common.h"
#include "guide.h"
#include <WiFi.h>
#include <ArduinoJson.h>
#include <esp_http_client.h>
#include <esp_crt_bundle.h>

#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif

namespace helper {

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}
const uint16_t C_BLACK = rgb(0, 0, 0), C_WHITE = rgb(255, 255, 255), C_GREY = rgb(140, 140, 150);
const uint16_t C_DARK = rgb(44, 46, 58), C_PANEL = rgb(24, 26, 34), C_BACK = rgb(30, 22, 60);
const uint16_t C_YELLOW = rgb(255, 220, 40), C_CYAN = rgb(60, 220, 255), C_PURPLE = rgb(170, 110, 255);
const uint16_t C_GREEN = rgb(60, 220, 90), C_RED = rgb(235, 50, 40);

const int W = 320, H = 240;

enum State { TYPE, WAIT, ANSWER };
State state = TYPE;
uint32_t frameNo = 0;

const bool HAVE_KEYS = sizeof(WIFI_SSID) > 1 && sizeof(ANTHROPIC_API_KEY) > 1;

// ---------- the question ----------
const int Q_MAX = 60;
char question[Q_MAX + 1] = "";
int qLen = 0;

// ---------- the keyboard ----------
const int KCOLS = 10, KROWS = 4;
const char* const KEYS[3] = {"QWERTYUIOP", "ASDFGHJKL?", "ZXCVBNM123"};
// the bottom row has three wide keys
enum { K_SPACE, K_DEL, K_ASK };
const int WIDE_X[4] = {0, 4, 7, 10};  // columns where each wide key starts, and the end
const char* const WIDE_NAME[3] = {"SPACE", "DELETE", "ASK!"};
int kx = 0, ky = 0;
const int KX0 = 10, KY0 = 70, KW = 30, KH = 27;

int wideAt(int col) { return col < WIDE_X[1] ? K_SPACE : col < WIDE_X[2] ? K_DEL : K_ASK; }

// ---------- the answer ----------
String answer;
const char* answerBy = "";
const int MAX_LINES = 90, VISIBLE = 11;
uint16_t lineStart[MAX_LINES], lineLen[MAX_LINES];
int nLines = 0, scroll = 0;

void text(const char* s, int x, int y, const lgfx::IFont* f, uint16_t col, textdatum_t d = textdatum_t::top_center) {
  cv.setFont(f);
  cv.setTextDatum(d);
  cv.setTextColor(col);
  cv.drawString(s, x, y);
}

// cuts the answer into lines that fit the screen, breaking at spaces
void wrapAnswer() {
  nLines = 0;
  scroll = 0;
  cv.setFont(&fonts::Font2);
  const int maxW = W - 20;
  int n = answer.length(), i = 0;
  static char buf[80];
  while (i < n && nLines < MAX_LINES) {
    while (i < n && answer[i] == ' ') i++;
    int start = i, lastSpace = -1, len = 0;
    while (i < n && answer[i] != '\n' && len < 78) {
      buf[len++] = answer[i];
      buf[len] = 0;
      if (cv.textWidth(buf) > maxW) { len--; break; }
      if (answer[i] == ' ') lastSpace = i;
      i++;
    }
    if (i < n && answer[i] == '\n') {
      lineStart[nLines] = start; lineLen[nLines] = i - start; nLines++;
      i++;
      continue;
    }
    if (i < n && lastSpace > start) i = lastSpace;  // break at the last space, not inside a word
    lineStart[nLines] = start; lineLen[nLines] = i - start; nLines++;
  }
}

void showAnswer(const String& a, const char* by) {
  answer = a;
  answerBy = by;
  wrapAnswer();
  state = ANSWER;
  leds::level(0.2f);
  leds::flash(120, 60, 255);
  M5.Speaker.tone(1320, 80);
}

// ---------- the offline helper ----------
// lower case, and without the endings that do not matter: "docking" and "docks" become "dock"
void stem(const char* w, int len, char* out) {
  if (len > 15) len = 15;
  for (int i = 0; i < len; i++) out[i] = tolower((unsigned char)w[i]);
  if (len > 5 && !strncmp(out + len - 3, "ing", 3)) len -= 3;
  else if (len > 4 && !strncmp(out + len - 2, "ed", 2)) len -= 2;
  else if (len > 3 && out[len - 1] == 's') len -= 1;
  out[len] = 0;
}

// is this (already stemmed) word one of the words in the list?
bool inList(const char* word, const char* list) {
  char k[16];
  const char* p = list;
  while (*p) {
    while (*p == ' ') p++;
    const char* e = p;
    while (*e && *e != ' ') e++;
    if (e > p) {
      stem(p, e - p, k);
      if (!strcmp(k, word)) return true;
    }
    p = e;
  }
  return false;
}

String offlineAnswer() {
  // "WHAT LEVEL AM I", "MY RANK", "HOW MUCH XP": that is about you, not about the rules
  if (!strncmp(question, "MY ", 3) || strstr(question, " MY ") || strstr(question, "AM I") || strstr(question, "XP") ||
      strstr(question, "RANK") || strstr(question, "PROGRESS") || strstr(question, "HAVE I"))
    return profileSummary(false);
  // split the question into words
  static char words[14][16];
  int nw = 0;
  const char* p = question;
  while (*p && nw < 14) {
    while (*p && !isalnum((unsigned char)*p)) p++;
    const char* e = p;
    while (*e && isalnum((unsigned char)*e)) e++;
    if (e - p >= 2) {
      // little words say nothing about what the question is about
      stem(p, e - p, words[nw]);
      if (!inList(words[nw], "how what why when where who do does did is are can the an to in on of it my me you i with for and")) nw++;
    }
    p = e;
  }
  // which game is it about?
  int gameHits[N_GAMEWORDS] = {0};
  for (int g = 0; g < N_GAMEWORDS; g++)
    for (int i = 0; i < nw; i++)
      if (inList(words[i], GAME_WORDS[g])) gameHits[g]++;

  int best = -1, bestScore = 0;
  for (int f = 0; f < N_FACTS; f++) {
    int topic = 0;
    for (int i = 0; i < nw; i++)
      if (inList(words[i], FACTS[f].keys)) topic++;
    if (topic == 0) continue;
    int score = topic * 3 + gameHits[FACTS[f].game] * 2;
    if (score > bestScore) { bestScore = score; best = f; }
  }
  if (best >= 0) return FACTS[best].answer;
  // a game was named but nothing else: tell them about that game
  for (int g = 1; g < N_GAMEWORDS; g++)
    if (gameHits[g])
      for (int f = 0; f < N_FACTS; f++)
        if (FACTS[f].game == g) return FACTS[f].answer;
  if (best >= 0) return FACTS[best].answer;
  return "I do not know that one by heart. Try naming the game and one thing, like: COURIER DOCK, "
         "JALOPY WING, PAN PANIC SALT, MOON MAIL LANDING, or WHAT GAMES ARE THERE.";
}

// Cat AI is a cat, so the offline answers get a cat's hello and goodbye. The answer itself stays as it is.
String catTalk(const String& a) {
  static const char* const OPEN[] = {"Meow! ", "Purrr... ", "Mrrow! ", "*stretches* Meow. ", "*ears up* ", "Mew! "};
  static const char* const CLOSE[] = {" Meow!", " *purr*", " Now, where is my fish?", " *knocks a pen off the table*",
                                      " Time for a nap.", " Purr purr.", " *chases own tail*"};
  return String(OPEN[random(6)]) + a + CLOSE[random(7)];
}

// ---------- the real AI: Claude, over WiFi ----------
enum { JOB_IDLE, JOB_RUNNING, JOB_OK, JOB_FAILED };
volatile int jobState = JOB_IDLE;
String jobAnswer;  // the answer, or why it failed
uint32_t waitT = 0;

// writes s into a JSON string, with the awkward characters escaped
void jsonEscape(String& out, const char* s) {
  for (; *s; s++) {
    char c = *s;
    if (c == '"' || c == '\\') { out += '\\'; out += c; }
    else if (c == '\n') out += "\\n";
    else if ((unsigned char)c >= 0x20) out += c;
  }
}

// The screen font only has plain letters: turn curly quotes and long dashes into
// plain ones and drop anything else it cannot draw.
String plainText(const char* s) {
  String out;
  for (const uint8_t* p = (const uint8_t*)s; *p; p++) {
    if (*p < 0x80) { out += (char)(*p == '\t' ? ' ' : *p); continue; }
    if (p[0] == 0xE2 && p[1] == 0x80 && p[2]) {
      uint8_t c = p[2];
      if (c == 0x98 || c == 0x99) out += '\'';
      else if (c == 0x9C || c == 0x9D) out += '"';
      else if (c == 0x93 || c == 0x94) out += '-';
      else if (c == 0xA6) out += "...";
      p += 2;
      continue;
    }
    while ((p[1] & 0xC0) == 0x80) p++;  // skip the rest of this character
  }
  return out;
}

void askTask(void*) {
  String body;
  body.reserve(sizeof(GUIDE) + 3000);
  // Thinking is always on for this model; "low" effort keeps the wait short. max_tokens
  // has room for that thinking, the prompt keeps the answer itself short.
  body += "{\"model\":\"" AI_MODEL "\",\"max_tokens\":2000,\"fallbacks\":\"default\","
          "\"output_config\":{\"effort\":\"low\"},\"system\":\"";
  jsonEscape(body,
    "You are Cat AI, the friendly helper cat inside M5 Arcade, a home-made handheld game console. "
    "Your name is Cat AI and you really are a cat: talk like a playful cat, with meows, purrs and little "
    "cat thoughts about fish, naps, yarn and knocking things off tables. But the answer always comes "
    "first and must be correct and clear; the cat act is the fun around it, never instead of it. A child types a "
    "short question on a tiny on-screen keyboard and reads your answer on a 320x240 pixel screen. "
    "Answer in at most 60 words of plain text: no markdown, no lists, no emoji, only plain ASCII "
    "characters. Be friendly and concrete, and say which buttons to press when that helps. The "
    "question is in capital letters with no punctuation and may have typos. Use the facts below; "
    "if they do not cover it, say so and give your best short tip. For questions that are not about "
    "these games, still answer kindly in one or two sentences. The console itself is called CAT5. You "
    "are told below how far this player is; use it when they ask about their level, rank or progress.\n\n");
  jsonEscape(body, GUIDE);
  jsonEscape(body, ("\nABOUT THIS PLAYER: " + profileSummary(true) +
                    (arcadeTiltWanted() ? " Tilt steering (GYROSCOPE) is switched on." : " Tilt steering (GYROSCOPE) is switched off.")).c_str());
  body += "\",\"messages\":[{\"role\":\"user\",\"content\":\"";
  jsonEscape(body, question);
  body += "\"}]}";

  String resp;
  int status = 0;
  esp_http_client_config_t cfg = {};
  cfg.url = "https://api.anthropic.com/v1/messages";
  cfg.method = HTTP_METHOD_POST;
  cfg.timeout_ms = 45000;
  cfg.crt_bundle_attach = esp_crt_bundle_attach;  // checks that it really is Anthropic's server
  esp_http_client_handle_t c = esp_http_client_init(&cfg);
  bool ok = c != nullptr;
  if (ok) {
    esp_http_client_set_header(c, "content-type", "application/json");
    esp_http_client_set_header(c, "x-api-key", ANTHROPIC_API_KEY);
    esp_http_client_set_header(c, "anthropic-version", "2026-10-21");
    esp_http_client_set_header(c, "anthropic-beta", "server-side-fallback-2026-07-01");
    ok = esp_http_client_open(c, body.length()) == ESP_OK &&
         esp_http_client_write(c, body.c_str(), body.length()) == (int)body.length();
    body = String();  // the reply needs the memory
    if (ok) {
      esp_http_client_fetch_headers(c);
      status = esp_http_client_get_status_code(c);
      static char buf[513];
      int n;
      while ((n = esp_http_client_read(c, buf, sizeof(buf) - 1)) > 0 && resp.length() < 20000) {
        buf[n] = 0;
        resp += buf;
      }
    }
    esp_http_client_close(c);
    esp_http_client_cleanup(c);
  }

  int result = JOB_FAILED;
  if (!ok || status == 0) {
    jobAnswer = "no answer from the internet";
  } else {
    JsonDocument doc;
    if (deserializeJson(doc, resp)) {
      jobAnswer = "the reply was garbled";
    } else if (status != 200) {
      // 401 = wrong key, 429 = too many questions, 5xx = Claude is busy
      jobAnswer = "Claude said no (" + String(status) + "): " + plainText(doc["error"]["message"] | "unknown error");
    } else if (!strcmp(doc["stop_reason"] | "", "refusal")) {
      jobAnswer = "Claude would not answer that one";
    } else {
      String out;
      for (JsonObject block : doc["content"].as<JsonArray>())
        if (!strcmp(block["type"] | "", "text")) out += plainText(block["text"] | "");
      out.trim();
      if (out.length()) { jobAnswer = out; result = JOB_OK; }
      else jobAnswer = "the reply was empty";
    }
  }
  jobState = result;
  vTaskDelete(nullptr);
}

bool online() { return HAVE_KEYS && WiFi.status() == WL_CONNECTED; }

void ask() {
  if (qLen == 0) { M5.Speaker.tone(200, 120); return; }
  M5.Speaker.tone(880, 60);
  profileXP(2);  // curious cats level up
  if (online()) {
    jobState = JOB_RUNNING;
    waitT = millis();
    // the secure connection needs a roomy stack of its own
    if (xTaskCreate(askTask, "ask", 12288, nullptr, 1, nullptr) == pdPASS) {
      state = WAIT;
      leds::level(1);
      return;
    }
    jobState = JOB_IDLE;
  }
  showAnswer(catTalk(offlineAnswer()), "CAT AI (OFFLINE)");
}

// ---------- typing ----------
void typeChar(char c) {
  if (qLen >= Q_MAX) { M5.Speaker.tone(200, 80); return; }
  if (c == ' ' && (qLen == 0 || question[qLen - 1] == ' ')) return;
  question[qLen++] = c;
  question[qLen] = 0;
  M5.Speaker.tone(700, 15);
}

void del() {
  if (qLen > 0) question[--qLen] = 0;
  M5.Speaker.tone(500, 15);
}

void pressKey() {
  if (ky < 3) { typeChar(KEYS[ky][kx]); return; }
  switch (wideAt(kx)) {
    case K_SPACE: typeChar(' '); break;
    case K_DEL: del(); break;
    default: ask(); break;
  }
}

// a held arrow repeats, so crossing the keyboard is quick
bool step(m5::Button_Class& b) { return b.wasPressed() || (b.pressedFor(350) && frameNo % 3 == 0); }

void updateType() {
  int dx = 0, dy = 0;
  if (step(pad::Left)) dx = -1;
  if (step(pad::Right)) dx = 1;
  if (step(pad::Up)) dy = -1;
  if (step(pad::Down)) dy = 1;
  if (dx && ky == 3) {  // on the bottom row left and right jump from one wide key to the next
    int k = (wideAt(kx) + dx + 3) % 3;
    kx = WIDE_X[k];
  } else if (dx) {
    kx = (kx + dx + KCOLS) % KCOLS;
  }
  if (dy) ky = (ky + dy + KROWS) % KROWS;

  // the three M5 buttons: A = next key (and on to the next row), C = next row, B = type
  if (step(M5.BtnA)) {
    if (ky == 3) {
      int k = wideAt(kx) + 1;
      if (k > K_ASK) { kx = 0; ky = 0; } else kx = WIDE_X[k];
    } else if (++kx >= KCOLS) { kx = 0; ky++; }
  }
  if (M5.BtnC.wasPressed()) ky = (ky + 1) % KROWS;

  if (M5.BtnB.wasPressed() || pad::A.wasPressed()) pressKey();
  else if (step(pad::B)) del();
  else if (pad::Start.wasPressed()) ask();
}

// ---------- drawing ----------
// Cat AI's face: the neon cat from the standby show. mood 0 = listening, 1 = thinking, 2 = answering
void drawRobot(int x, int y, int mood) {
  drawNeonCat(x + 14, y + 11, 9, frameNo * (mood == 1 ? 0.2f : 0.04f));
}

void drawTop(const char* title, int mood) {
  cv.fillRect(0, 0, W, H, C_BACK);
  cv.fillRect(0, 0, W, 24, C_BLACK);
  drawRobot(6, 3, mood);
  text(title, 40, 4, &fonts::Font2, C_YELLOW, textdatum_t::top_left);
  const char* net = !HAVE_KEYS ? "offline" : WiFi.status() == WL_CONNECTED ? "online (Claude)" : "WiFi...";
  text(net, W - 6, 8, &fonts::Font0, online() ? C_GREEN : C_GREY, textdatum_t::top_right);
}

void hints(const char* a, const char* b, const char* c) {
  cv.fillRect(0, 220, W, 20, C_PANEL);
  const char* h[3] = {a, b, c};
  for (int i = 0; i < 3; i++) {
    cv.fillRoundRect(64 + i * 96 - 46, 222, 92, 16, 5, C_DARK);
    text(h[i], 64 + i * 96, 226, &fonts::Font0, C_WHITE);
  }
}

void drawType() {
  drawTop("CAT AI", 0);

  // what has been typed so far, on two lines
  cv.fillRoundRect(6, 27, 308, 38, 5, C_BLACK);
  cv.drawRoundRect(6, 27, 308, 38, 5, C_PURPLE);
  if (qLen == 0) {
    text("Ask about a game, like: HOW DO I DOCK", 12, 39, &fonts::Font0, C_GREY, textdatum_t::top_left);
  }
  cv.setFont(&fonts::Font2);
  static char line[Q_MAX + 2];
  int cut = qLen;  // the first line holds as much as fits
  strcpy(line, question);
  while (cut > 0 && cv.textWidth(line) > 290) line[--cut] = 0;
  text(line, 12, 30, &fonts::Font2, C_WHITE, textdatum_t::top_left);
  int endX = 12 + cv.textWidth(line), endY = 30;
  if (cut < qLen) {
    text(question + cut, 12, 46, &fonts::Font2, C_WHITE, textdatum_t::top_left);
    endX = 12 + cv.textWidth(question + cut); endY = 46;
  }
  if ((frameNo / 8) % 2) cv.fillRect(endX + 1, endY + 1, 2, 14, C_YELLOW);  // the blinking cursor

  // the keyboard
  for (int r = 0; r < 3; r++)
    for (int c = 0; c < KCOLS; c++) {
      bool on = r == ky && c == kx;
      int x = KX0 + c * KW, y = KY0 + r * KH;
      cv.fillRoundRect(x + 1, y + 1, KW - 2, KH - 2, 4, on ? C_YELLOW : C_DARK);
      char s[2] = {KEYS[r][c], 0};
      text(s, x + KW / 2, y + 6, &fonts::Font2, on ? C_BLACK : C_WHITE);
    }
  for (int k = 0; k < 3; k++) {
    bool on = ky == 3 && wideAt(kx) == k;
    int x = KX0 + WIDE_X[k] * KW, w = (WIDE_X[k + 1] - WIDE_X[k]) * KW, y = KY0 + 3 * KH;
    uint16_t col = on ? C_YELLOW : k == K_ASK ? C_GREEN : k == K_DEL ? C_RED : C_DARK;
    cv.fillRoundRect(x + 1, y + 1, w - 2, KH - 2, 4, col);
    text(WIDE_NAME[k], x + w / 2, y + 6, &fonts::Font2, on || k == K_ASK ? C_BLACK : C_WHITE);
  }

  char count[24];
  snprintf(count, sizeof(count), "%d of %d letters", qLen, Q_MAX);
  text(count, 160, 182, &fonts::Font0, qLen >= Q_MAX ? C_RED : C_GREY);
  text(pad::present ? "arrows: move   A: type   B: delete   START: ask"
                    : "A: next key   B: type   C: next row", 160, 196, &fonts::Font0, C_GREY);
  text("hold SELECT + START (or A + B + C) for the menu", 160, 208, &fonts::Font0, C_GREY);
  hints("NEXT KEY", "TYPE", "NEXT ROW");
  cv.pushSprite(0, 0);
}

void drawWait() {
  drawTop("CAT AI IS THINKING", 1);
  text(question, 160, 50, &fonts::Font2, C_GREY);
  // the big neon cat, with stars rushing past while it thinks
  static const uint16_t STREAK[4] = {C_CYAN, C_PURPLE, C_YELLOW, C_GREEN};
  cv.fillRect(0, 66, W, 106, C_BLACK);
  cv.setClipRect(0, 66, W, 106);
  int cx = 160, cy = 116;
  for (int i = 0; i < 28; i++) {
    float a = i * 0.2244f, r = 58 + (frameNo * 5 + i * 37) % 110;
    cv.drawLine(cx + (int)(r * cosf(a)), cy + (int)(r * sinf(a)), cx + (int)((r + 14) * cosf(a)), cy + (int)((r + 14) * sinf(a)), STREAK[i % 4]);
  }
  cv.clearClipRect();
  drawNeonCat(cx, cy, 36 + 2 * sinf(frameNo * 0.2f), frameNo * 0.12f);
  for (int i = 0; i < 3; i++)
    cv.fillCircle(cx - 14 + i * 14, 180, 3, (int)(frameNo / 6) % 3 == i ? C_YELLOW : C_DARK);
  char s[32];
  snprintf(s, sizeof(s), "thinking... %d s", (int)((millis() - waitT) / 1000));
  text(s, 160, 192, &fonts::Font2, C_WHITE);
  hints("", "PLEASE WAIT", "");
  cv.pushSprite(0, 0);
}

void drawAnswer() {
  drawTop(answerBy, 2);
  text(question, 10, 27, &fonts::Font0, C_CYAN, textdatum_t::top_left);
  cv.setFont(&fonts::Font2);
  cv.setTextDatum(textdatum_t::top_left);
  cv.setTextColor(C_WHITE);
  for (int i = 0; i < VISIBLE && scroll + i < nLines; i++) {
    String l = answer.substring(lineStart[scroll + i], lineStart[scroll + i] + lineLen[scroll + i]);
    cv.drawString(l.c_str(), 10, 39 + i * 16);
  }
  if (scroll > 0) cv.fillTriangle(308, 44, 303, 52, 313, 52, C_YELLOW);
  if (scroll + VISIBLE < nLines && (frameNo / 8) % 2) cv.fillTriangle(308, 212, 303, 204, 313, 204, C_YELLOW);
  hints(nLines > VISIBLE ? "UP" : "", "ASK AGAIN", nLines > VISIBLE ? "DOWN" : "");
  cv.pushSprite(0, 0);
}

// ---------- main ----------
void setup() {
  Serial.println("CAT AI boot");
  if (HAVE_KEYS) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
  question[0] = 0; qLen = 0;
  kx = ky = 0;
  state = TYPE;
}

void loop() {
  frameNo++;
  arcadeUpdate();
  switch (state) {
    case TYPE:
      leds::level(0.15f);
      updateType();
      break;
    case WAIT:
      if (jobState == JOB_OK) {
        showAnswer(jobAnswer, "CAT AI SAYS");
      } else if (jobState == JOB_FAILED) {
        // the real AI could not answer: say why, then give the offline answer
        showAnswer("(" + jobAnswer + ", so here is my offline answer)\n" + catTalk(offlineAnswer()), "CAT AI (OFFLINE)");
      }
      break;
    case ANSWER:
      if (step(M5.BtnA) || step(pad::Up)) { if (scroll > 0) scroll--; }
      if (step(M5.BtnC) || step(pad::Down)) { if (scroll + VISIBLE < nLines) scroll++; }
      if (okPressed() || pad::B.wasPressed()) {
        question[0] = 0; qLen = 0;
        kx = ky = 0;
        state = TYPE;
        M5.Speaker.tone(700, 30);
      }
      break;
  }
  switch (state) {
    case TYPE: drawType(); break;
    case WAIT: drawWait(); break;
    case ANSWER: drawAnswer(); break;
  }
}

}  // namespace helper

const Game GAME_HELPER = {helper::setup, helper::loop, nullptr};
