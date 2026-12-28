// The environment as each system has it for paths: wide on Windows, bytes elsewhere
#pragma once
#include <cstdlib>
#ifdef _WIN32
#define SLUG_ENV(name) _wgetenv(L##name)
#else
#define SLUG_ENV(name) getenv(name)
#endif
