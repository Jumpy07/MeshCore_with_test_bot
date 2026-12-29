#pragma once

// Replies to "test" messages on the public #test channel.
// Plain C++ with no Arduino dependencies, so the logic can be tested off-device.

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define TESTBOT_MIN_GAP_MS      15000UL   // at most one reply per 15 s overall
#define TESTBOT_SENDER_GAP_MS   60000UL   // at most one reply per minute to each sender
#define TESTBOT_MAX_SENDERS     8
#define TESTBOT_MAX_NAME        32        // bytes of a sender's name to echo back
#define TESTBOT_ROBOT           "\xF0\x9F\xA4\x96"

// 128-bit key of the public hashtag channel: first 16 bytes of sha256("#test")
static const uint8_t TESTBOT_CHANNEL_KEY[16] = {
  0x9c, 0xd8, 0xfc, 0xf2, 0x2a, 0x47, 0x33, 0x3b, 0x59, 0x1d, 0x96, 0xa2, 0xb8, 0x48, 0xb7, 0x3f
};

class TestBot {
  struct Seen { uint32_t name_hash; uint32_t at; bool used; };
  Seen _seen[TESTBOT_MAX_SENDERS];
  int _next;
  uint32_t _last_reply;
  bool _has_replied;

  static char lower(char c) { return (c >= 'A' && c <= 'Z') ? c + 32 : c; }
  static bool isAlnum(char c) { c = lower(c); return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'); }

  static bool startsWithNoCase(const char* s, const char* prefix) {
    while (*prefix) {
      if (lower(*s++) != *prefix++) return false;
    }
    return true;
  }

  static uint32_t hashName(const char* s) {   // FNV-1a
    uint32_t h = 2166136261UL;
    while (*s) { h ^= (uint8_t)*s++; h *= 16777619UL; }
    return h;
  }

public:
  bool enabled;

  TestBot() : _next(0), _last_reply(0), _has_replied(false), enabled(true) {
    memset(_seen, 0, sizeof(_seen));
  }

  // true if a sender's name marks it as a bot: the robot emoji, or "bot" as a whole word
  static bool isBotName(const char* name) {
    if (strstr(name, TESTBOT_ROBOT)) return true;
    for (const char* p = name; *p; p++) {
      if (startsWithNoCase(p, "bot") && !isAlnum(p[3]) && (p == name || !isAlnum(p[-1]))) return true;
    }
    return false;
  }

  // Splits "<sender>: <text>". Returns true, with the sender's name, if it is a test message to answer.
  static bool parse(const char* msg, const char* own_name, char sender[TESTBOT_MAX_NAME + 1]) {
    const char* sep = strstr(msg, ": ");
    if (sep == NULL || sep == msg) return false;

    size_t n = sep - msg;
    if (n > TESTBOT_MAX_NAME) {
      n = TESTBOT_MAX_NAME;
      while (n > 0 && ((uint8_t)msg[n] & 0xC0) == 0x80) n--;   // don't cut a UTF-8 character in half
    }
    memcpy(sender, msg, n);
    sender[n] = 0;

    const char* text = sep + 2;
    while (*text == ' ') text++;
    if (!startsWithNoCase(text, "test")) return false;   // also skips replies starting "Bot:" or the emoji
    return strcmp(sender, own_name) != 0 && !isBotName(sender);
  }

  // Applies the rate limits; records the reply when it is allowed.
  bool allow(const char* sender, uint32_t now) {
    if (_has_replied && now - _last_reply < TESTBOT_MIN_GAP_MS) return false;

    uint32_t h = hashName(sender);
    int slot = -1;
    for (int i = 0; i < TESTBOT_MAX_SENDERS; i++) {
      if (_seen[i].used && _seen[i].name_hash == h) {
        if (now - _seen[i].at < TESTBOT_SENDER_GAP_MS) return false;
        slot = i;
        break;
      }
    }
    if (slot < 0) {
      slot = _next;
      _next = (_next + 1) % TESTBOT_MAX_SENDERS;
    }
    _seen[slot].name_hash = h;
    _seen[slot].at = now;
    _seen[slot].used = true;
    _last_reply = now;
    _has_replied = true;
    return true;
  }

  // Writes "<node>: (robot) Bot: @[sender] received by <node>, N hops". Returns its length.
  static int format(char* dest, size_t size, const char* own_name, const char* sender, int hops) {
    int n = snprintf(dest, size, "%s: " TESTBOT_ROBOT " Bot: @[%s] received by %s, %d hop%s%s",
                     own_name, sender, own_name, hops, hops == 1 ? "" : "s", hops == 0 ? " (direct)" : "");
    if (n < 0) return 0;
    return n < (int)size ? n : (int)size - 1;
  }
};
