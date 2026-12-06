#include <stdio.h>

int lookup_bug(void) {
  int table[256] = {0};
  int c = getchar();
  return table[c];  // EXPECT: OOB
}

int lookup_checked_safe(void) {
  int table[256] = {0};
  int c = getchar();
  if (c < 0)
    return 0;
  return table[c];
}
