#include <stdio.h>

int scale_bug(void) {
  int c = getchar();
  return c * 10000000;  // EXPECT: INT_OVERFLOW
}

int scale_safe(void) {
  int c = getchar();
  return c * 1000000;
}
