#pragma once

#include <stddef.h>

inline void copyCStr(char* dst, size_t size, const char* src) {
  if (size == 0) return;
  size_t i = 0;
  if (src) {
    for (; src[i] && i + 1 < size; i++) dst[i] = src[i];
  }
  dst[i] = 0;
}

inline void copyUtf8(char* dst, size_t size, const char* src) {
  if (size == 0) return;
  if (!src) src = "";
  size_t j = 0;
  size_t i = 0;
  while (src[i] && j + 1 < size) {
    unsigned char c = (unsigned char)src[i];
    size_t need = 1;
    if (c < 0x20) {
      i++;
      continue;
    } else if (c < 0x80) {
      need = 1;
    } else if ((c & 0xE0) == 0xC0) {
      need = 2;
    } else if ((c & 0xF0) == 0xE0) {
      need = 3;
    } else if ((c & 0xF8) == 0xF0) {
      need = 4;
    } else {
      i++;
      continue;
    }
    if (j + need >= size) break;
    bool ok = true;
    for (size_t k = 0; k < need; k++) {
      unsigned char cc = (unsigned char)src[i + k];
      if (cc == 0 || (k > 0 && (cc & 0xC0) != 0x80)) {
        ok = false;
        break;
      }
    }
    if (!ok) break;
    for (size_t k = 0; k < need; k++) dst[j++] = src[i + k];
    i += need;
  }
  dst[j] = 0;
}

inline void trimAscii(char* text) {
  if (!text) return;
  size_t start = 0;
  while (text[start] == ' ') start++;
  size_t len = 0;
  while (text[start + len]) len++;
  while (len > 0 && text[start + len - 1] == ' ') len--;
  for (size_t i = 0; i < len; i++) text[i] = text[start + i];
  text[len] = 0;
}

inline void makeHostname(const char* name, char* out, size_t size) {
  if (size == 0) return;
  size_t limit = size - 1;
  if (limit > 24) limit = 24;
  size_t j = 0;
  bool dash = false;
  for (size_t i = 0; name && name[i] && j < limit; i++) {
    unsigned char c = (unsigned char)name[i];
    if (c >= 'A' && c <= 'Z') c = (unsigned char)(c - 'A' + 'a');
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
      out[j++] = (char)c;
      dash = false;
    } else if (c == ' ' || c == '-' || c == '_') {
      if (j > 0 && !dash && j < limit) {
        out[j++] = '-';
        dash = true;
      }
    }
  }
  if (j > 0 && out[j - 1] == '-') j--;
  out[j] = 0;
  if (j == 0) copyCStr(out, size, "caniwakeup");
}
