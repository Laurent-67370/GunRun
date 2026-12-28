// The build of 10 February 2010 turned into the one of 22 February 2010, which the translated code belongs to, in memory
// as the game starts. The player's file stays as it is. The differences (generated/other_build.inc, made by
// xx/engine/build/make.cpp) are derived from the game: local only, never in the source folder.
//   0  size of the new one, number of pieces: 4 bytes each, little-endian
//   8  pieces: length, place in the old one: 4 bytes each
//   .. for every byte of the new one, what has to be added to the old one's
// all of it packed with deflate. Old and new: the file's head, then the program as it stands in memory.
#pragma once
#include <cstdint>
#include <cstring>
#include <vector>

namespace other_build {
using Bytes = std::vector<uint8_t>;

// Deflate. False if the data is damaged.
inline bool Unpack(const uint8_t *in, size_t size, Bytes &out) {
  struct Codes {
    uint16_t count[16]{}, symbol[288]{};
    void Make(const uint8_t *lengths, int n) {
      std::memset(count, 0, sizeof count);
      for (int i = 0; i < n; i++) count[lengths[i]]++;
      count[0] = 0;
      uint16_t at[16]{};
      for (int i = 1; i < 15; i++) at[i + 1] = uint16_t(at[i] + count[i]);
      for (int i = 0; i < n; i++)
        if (lengths[i]) symbol[at[lengths[i]]++] = uint16_t(i);
    }
  };
  size_t at = 0;
  uint32_t held = 0;
  int bits = 0;
  bool bad = false;
  const auto take = [&](int n) {
    while (bits < n) {
      if (at >= size) return bad = true, 0u;
      held |= uint32_t(in[at++]) << bits, bits += 8;
    }
    const uint32_t v = held & ((1u << n) - 1);
    held >>= n, bits -= n;
    return v;
  };
  const auto next = [&](const Codes &c) {
    int code = 0, first = 0, index = 0;
    for (int n = 1; n < 16 && !bad; n++) {
      code |= int(take(1));
      if (code - c.count[n] < first) return int(c.symbol[index + code - first]);
      index += c.count[n], first = (first + c.count[n]) << 1, code <<= 1;
    }
    bad = true;
    return 256;
  };
  static const uint16_t kLength[] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258},
      kBack[] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
  static const uint8_t kOrder[] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
  for (bool last = false; !last && !bad;) {
    last = take(1);
    const uint32_t kind = take(2);
    if (kind == 0) {
      held = 0, bits = 0;
      if (at + 4 > size) return false;
      const size_t n = in[at] | in[at + 1] << 8;
      at += 4;
      if (at + n > size) return false;
      out.insert(out.end(), in + at, in + at + n);
      at += n;
      continue;
    }
    if (kind == 3) return false;
    uint8_t lengths[320]{};
    int literals = 288, backs = 30;
    if (kind == 1) {
      for (int i = 0; i < 288; i++) lengths[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
      for (int i = 0; i < 30; i++) lengths[288 + i] = 5;
    } else {
      literals = int(take(5)) + 257, backs = int(take(5)) + 1;
      const int n = int(take(4)) + 4;
      if (literals > 286 || backs > 30) return false;
      for (int i = 0; i < n; i++) lengths[kOrder[i]] = uint8_t(take(3));
      Codes c;
      c.Make(lengths, 19);
      std::memset(lengths, 0, sizeof lengths);
      for (int i = 0; i < literals + backs && !bad;) {
        const int s = next(c);
        if (s < 16) {
          lengths[i++] = uint8_t(s);
          continue;
        }
        const uint8_t same = s == 16 && i ? lengths[i - 1] : 0;
        int times = s == 16 ? 3 + int(take(2)) : s == 17 ? 3 + int(take(3)) : 11 + int(take(7));
        if (i + times > literals + backs) return false;
        while (times--) lengths[i++] = same;
      }
    }
    Codes a, b;
    a.Make(lengths, literals);
    b.Make(lengths + literals, backs);
    for (int s; !bad && (s = next(a)) != 256;) {
      if (s < 256) {
        out.push_back(uint8_t(s));
        continue;
      }
      if ((s -= 257) > 28) return false;
      size_t n = kLength[s] + take(s < 8 || s == 28 ? 0 : (s - 4) / 4);
      const int d = next(b);
      if (d > 29) return false;
      const size_t back = kBack[d] + take(d < 4 ? 0 : (d - 2) / 2);
      if (back > out.size()) return false;
      while (n--) out.push_back(out[out.size() - back]);
    }
  }
  return !bad;
}

// Empty if something doesn't fit.
inline Bytes Make(const Bytes &old, const uint8_t *packed, size_t size) {
  Bytes d;
  d.reserve(size_t(24) << 20);
  if (!Unpack(packed, size, d) || d.size() < 8) return {};
  const auto number = [&](size_t at) { return uint32_t(d[at]) | uint32_t(d[at + 1]) << 8 | uint32_t(d[at + 2]) << 16 | uint32_t(d[at + 3]) << 24; };
  const size_t whole = number(0), pieces = number(4), from = 8 + 8 * pieces;
  if (pieces > d.size() / 8 || from + whole != d.size()) return {};
  Bytes made(d.begin() + from, d.end());
  size_t at = 0;
  for (size_t i = 0; i < pieces; i++) {
    const size_t n = number(8 + 8 * i), place = number(12 + 8 * i);
    if (n > whole - at || place > old.size() || n > old.size() - place) return {};
    for (size_t k = 0; k < n; k++) made[at + k] += old[place + k];
    at += n;
  }
  return at == whole ? made : Bytes{};
}
}  // namespace other_build
