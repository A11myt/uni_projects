// Tiny test helper for the host unit tests (no framework needed).
#pragma once
#include <cstdio>
#include <cmath>

static int g_failures = 0;
#define CHECK(cond)                                                        \
  do {                                                                     \
    if (!(cond)) {                                                         \
      std::printf("%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
      g_failures++;                                                        \
    }                                                                      \
  } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)
#define TEST_RESULT() (g_failures == 0 ? 0 : 1)
