// Read before every C++ file on Linux: standard headers that the source uses without naming them (the compiler's library on Windows brings them along; gcc's does not)
#pragma once
#ifdef __APPLE__  // (src/core/thread_mac.cpp: larger stacks)
#include <pthread.h>
extern "C" int xx_pthread_create(pthread_t* thread, const pthread_attr_t* given, void* (*run)(void*), void* with);
#define pthread_create xx_pthread_create
#endif
#include <algorithm>
#include <array>
#include <bit>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
