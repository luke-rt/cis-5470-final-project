#include <limits.h>
#include <stdio.h>

int counter_safe(void) {
  int s = 0;
  for (int i = 0; i < 100; i++)
    s = i * 2;
  return s;
}

int counter_scaled_bug(void) {
  int s = 0;
  for (int i = 0; i < 100; i++)
    s = i * 30000000;  // EXPECT: INT_OVERFLOW
  return s;
}

int sum_input_bug(void) {
  int total = 0;
  int c;
  while ((c = getchar()) != EOF)
    total = total + c;  // EXPECT: INT_OVERFLOW
  return total;
}

int post_loop_add_safe(void) {
  int i = 0;
  while (i < 10) i++;
  return (INT_MAX - 10) + i;
}

int post_loop_add_bug(void) {
  int i = 0;
  while (i < 10) i++;
  return (INT_MAX - 9) + i; // EXPECT: INT_OVERFLOW
}
