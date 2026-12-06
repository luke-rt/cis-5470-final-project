#include <limits.h>

static int identity(int x) {
  return x;
}

static int bounded(int x) {
  if (x < 0) return 0;
  if (x > 100) return 100;
  return x;
}

static int increment(int x) {
  return x + 1; // EXPECT: INT_OVERFLOW
}

static int safe_increment(int x) {
  return x + 1;
}

static void set_value(int *p, int x) {
  *p = x;
}

static int read_value(int *p) {
  return *p;
}

int return_bug(void) {
  return identity(INT_MAX) + 1; // EXPECT: INT_OVERFLOW
}

int return_safe(void) {
  return identity(100) + 1;
}

int argument_bug(void) {
  return increment(INT_MAX);
}

int argument_safe(void) {
  return safe_increment(100);
}

int bounded_return_safe(int x) {
  return bounded(x) * 1000;
}

int nested_calls_safe(void) {
  return safe_increment(identity(100));
}

int callee_store_bug(void) {
  int x = 0;
  set_value(&x, INT_MAX);
  return x + 1; // EXPECT: INT_OVERFLOW
}

int callee_store_safe(void) {
  int x = INT_MAX;
  set_value(&x, 100);
  return x + 1;
}

int callee_load_bug(void) {
  int x = INT_MAX;
  return read_value(&x) + 1; // EXPECT: INT_OVERFLOW
}

int callee_load_safe(void) {
  int x = 100;
  return read_value(&x) + 1;
}
