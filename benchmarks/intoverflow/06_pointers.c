#include <limits.h>

int pointer_read_bug(void) {
  int x = INT_MAX;
  int *p = &x;
  return *p + 1; // EXPECT: INT_OVERFLOW
}

int pointer_read_safe(void) {
  int x = INT_MAX - 1;
  int *p = &x;
  return *p + 1;
}

int may_alias_write_bug(int choose) {
  int x = INT_MAX, y = INT_MAX;
  int *p;
  if (choose) p = &x;
  else p = &y;
  *p = 0;
  return x + 1; // EXPECT: INT_OVERFLOW
}

int may_alias_write_safe(int choose) {
  int x = INT_MAX - 1, y = INT_MAX - 1;
  int *p;
  if (choose) p = &x;
  else p = &y;
  *p = 0;
  return x + 1;
}
