// A few plain lines for the check on a Deck, on stderr and only on Linux: what the screen offered and what is used. Every game
// writes the same beginnings ("screen:", "HDR:", "shader library:", "shader:"). No paths, no names of the PC.
#pragma once
#if defined(__linux__) || defined(__APPLE__)
#include <cstdio>
#include <string>
inline void Report(const std::string& line) { std::fprintf(stderr, "%s\n", line.c_str()); }
#else
#define Report(line) ((void)0)
#endif
