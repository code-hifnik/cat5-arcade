// The log: short lines about what the M5 saw and did (keys, menu, games), to hunt bugs with.
//
// Every line goes out over USB at once, as "L <boot>.<milliseconds> <text>".
// While a PC is listening (tools/m5log.py says "?" and then "~" once a second) that is all that happens.
// With no PC listening the lines are also kept on the M5: first in memory, then now and
// then written to the flash file system. There they form a ring of two small files:
// when /log0.txt is full it becomes /log1.txt, and the /log1.txt before it is thrown away.
// So the log never takes more than 2 x FILE_MAX of the flash, however long the M5 runs.
// The next time the PC listens it fetches the stored lines ("!") and wipes them ("#").

#include "common.h"
#include <LittleFS.h>
#include <Preferences.h>
#include <stdarg.h>

namespace {

const char* const F_NEW = "/log0.txt";
const char* const F_OLD = "/log1.txt";
const size_t FILE_MAX = 8 * 1024;    // 16 KB in all: about 500 lines, the last 150 key presses
const uint32_t LISTEN_MS = 3000;   // no "~" for this long = the PC has gone
const uint32_t KEEP_MS = 30000;    // lines wait in memory at most this long (writing flash makes a game stutter)

char waiting[2048];                // lines not yet written to flash
size_t used = 0;
uint32_t firstT = 0;               // when the oldest waiting line was added
bool disk = false;
bool heard = false;
uint32_t heardT = 0;
uint16_t boots = 0;

bool listening() { return heard && millis() - heardT < LISTEN_MS; }

size_t fileSize(const char* name) {
  File f = LittleFS.open(name, "r");
  size_t n = f ? f.size() : 0;
  if (f) f.close();
  return n;
}

size_t sendFile(const char* name) {
  File f = LittleFS.open(name, "r");
  if (!f) return 0;
  uint8_t chunk[256];
  size_t total = 0;
  while (int n = f.read(chunk, sizeof(chunk))) {
    if (n < 0) break;
    Serial.write(chunk, n);
    total += n;
  }
  f.close();
  return total;
}

}  // namespace

namespace lg {

void flush() {
  if (!disk || !used) { used = 0; return; }
  if (fileSize(F_NEW) + used > FILE_MAX) {  // full: the newer file becomes the older one
    LittleFS.remove(F_OLD);
    LittleFS.rename(F_NEW, F_OLD);
  }
  File f = LittleFS.open(F_NEW, "a");
  if (f) {
    f.write((const uint8_t*)waiting, used);
    f.close();
  }
  used = 0;
}

void add(const char* fmt, ...) {
  char line[200];
  int n = snprintf(line, sizeof(line), "L %u.%lu ", (unsigned)boots, (unsigned long)millis());
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(line + n, sizeof(line) - n - 1, fmt, ap);
  va_end(ap);
  size_t len = strlen(line);
  line[len++] = '\n';
  Serial.write((const uint8_t*)line, len);
  if (!disk || listening()) return;  // the PC has it: nothing to keep
  if (used + len > sizeof(waiting)) flush();
  if (!used) firstT = millis();
  memcpy(waiting + used, line, len);
  used += len;
}

bool command(int ch) {
  if (ch == '?' || ch == '~') {  // "?" = who is there, "~" = I am still listening
    if (!listening()) flush();     // what was waiting in memory goes to the files, so that "!" sends it too
    if (ch == '?') {
      Serial.printf("\nLOGHELLO boot=%u stored=%u\n", (unsigned)boots,
                    (unsigned)(disk ? fileSize(F_OLD) + fileSize(F_NEW) : 0));
    }
    heard = true;
    heardT = millis();
    return true;
  }
  if (ch == '!') {  // send everything that is stored, oldest first
    flush();
    Serial.print("\nLOGDUMP BEGIN\n");
    size_t n = disk ? sendFile(F_OLD) + sendFile(F_NEW) : 0;
    Serial.printf("\nLOGDUMP END %u\n", (unsigned)n);
    heardT = millis();
    return true;
  }
  if (ch == '#') {  // the PC has saved it: wipe
    used = 0;
    if (disk) { LittleFS.remove(F_OLD); LittleFS.remove(F_NEW); }
    Serial.print("\nLOGCLEAR OK\n");
    return true;
  }
  return false;
}

void tick(bool quiet) {
#ifndef ARCADE_DEBUG  // in a test build the test hook reads the USB line and hands the bytes over
  while (Serial.available()) command(Serial.read());
#endif
  if (!used) return;
  // write when no key is held, so the stutter does not land in the middle of a move
  if (used > sizeof(waiting) * 3 / 4 || (quiet && millis() - firstT > KEEP_MS)) flush();
}

void begin() {
  Preferences p;
  p.begin("log", false);
  boots = p.getUShort("boots", 0) + 1;
  p.putUShort("boots", boots);
  p.end();
  disk = LittleFS.begin(true);  // true: make the file system the first time
  add("boot reason=%d disk=%d stored=%u", (int)esp_reset_reason(), (int)disk,
      (unsigned)(disk ? fileSize(F_OLD) + fileSize(F_NEW) : 0));
}

}  // namespace lg
