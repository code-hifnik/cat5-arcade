// To let the real Claude AI answer questions in ASK THE AI:
//   1. Copy this file to  secrets.h  (same folder). secrets.h is never put into git.
//   2. Fill in your WiFi name and password and an Anthropic API key
//      (from https://console.anthropic.com - every question costs a little money).
//   3. Build and upload again.
// Without secrets.h, or with empty values, the offline helper answers instead.
#pragma once

#ifndef WIFI_SSID
#define WIFI_SSID ""
#endif
#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD ""
#endif
#ifndef ANTHROPIC_API_KEY
#define ANTHROPIC_API_KEY ""
#endif

// Which Claude model answers. A smaller one such as "claude-haiku-5-5" is cheaper and faster.
#ifndef AI_MODEL
#define AI_MODEL "claude-opus-5-5"
#endif
