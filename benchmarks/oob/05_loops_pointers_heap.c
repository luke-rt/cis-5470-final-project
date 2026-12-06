#include <stdlib.h>

int after_loop_safe(void) {
  int a[11] = {0};
  int i = 0;
  while (i < 10) i++;
  return a[i];
}

int pointer_alias_bug(void) {
  int a[5] = {0};
  int *p = a;
  return p[5]; // EXPECT: OOB
}

int heap_bug(void) {
  int *p = malloc(10 * sizeof(int));
  p[10] = 1; // EXPECT: OOB
  free(p);
  return 0;
}
