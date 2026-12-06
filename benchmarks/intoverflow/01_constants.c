#include <limits.h>

int add_bug(void) {
  int x = INT_MAX;
  return x + 1;  // EXPECT: INT_OVERFLOW
}

int add_safe(void) {
  int x = INT_MAX - 1;
  return x + 1;
}

int mul_bug(void) {
  int x = 46341;
  return x * x;  // EXPECT: INT_OVERFLOW
}

int mul_safe(void) {
  int x = 46340;
  return x * x;
}
