#ifndef HUNT_CHECK_H
#define HUNT_CHECK_H
#include <cstdio>
#include <cstdlib>
#include <cstring>

static int g_fail = 0;
static int g_check = 0;

#define CHECK(cond) do { ++g_check; if (!(cond)) { \
  std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); ++g_fail; } } while (0)

#define CHECKMSG(cond, msg) do { ++g_check; if (!(cond)) { \
  std::fprintf(stderr, "FAIL %s:%d: %s (%s)\n", __FILE__, __LINE__, #cond, msg); ++g_fail; } } while (0)

static int hunt_summary(const char *name)
{
  std::printf("%s: %d checks, %d failures -> %s\n", name, g_check, g_fail,
              g_fail ? "FAIL" : "PASS");
  return g_fail ? 1 : 0;
}
#endif
