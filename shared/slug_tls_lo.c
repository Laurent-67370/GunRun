/* The beginning of the sides' variables that each thread has its own of (tools/sections.py) */
#ifdef __linux__ /* One copy: games345/slug_one_copy.h */
__attribute__((section("slugtls"), aligned(64))) char slug_tls_lo[16] = {1};
#else
__attribute__((section(".tls$6a"), aligned(64))) __thread char slug_tls_lo[16] = {1};
#endif
