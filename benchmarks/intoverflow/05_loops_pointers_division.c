#include <limits.h>

int after_loop_safe(void) {
  int i = 0;
  while (i < 10) i++;
  return i * 200000000;
}

int bounded_sum_safe(void) {
  int sum = 0;
  for (int i = 0; i < 10; i++) sum = sum + i;
  return sum;
}

int write_through_pointer_bug(void) {
  int x = 0;
  int *p = &x;
  *p = INT_MAX;
  return x + 1; // EXPECT: INT_OVERFLOW
}

int divide_bug(int a, int b) {
  if (b == 0) return 0;
  return a / b; // EXPECT: INT_OVERFLOW
}
