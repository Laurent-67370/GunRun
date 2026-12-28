// What the player finds in the core by name (MS6_SHOW), and one Windows call
#pragma once
#include <cstdio>
#ifdef _WIN32
#define MS6_SHOW __declspec(dllexport)
extern "C" __declspec(dllimport) unsigned long __stdcall GetEnvironmentVariableA(const char *, char *, unsigned long);
#else
#include <cstdlib>
#include <cstring>
#define MS6_SHOW __attribute__((visibility("default"), used))	// (and let through by shell/libretro/link.T)
inline unsigned long GetEnvironmentVariableA(const char *name, char *to, unsigned long room) {
	const char *v = getenv(name); const size_t n = v ? strlen(v) : 0;
	if (n && n < room) memcpy(to, v, n + 1);
	return n;
}
#endif
