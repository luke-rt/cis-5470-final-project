#include <stdlib.h>

void malloc_write_bug(void) {
  int *p = malloc(4 * sizeof(int));
  if (!p) return;
  p[4] = 1; // EXPECT: OOB
  free(p);
}

void malloc_write_safe(void) {
  int *p = malloc(4 * sizeof(int));
  if (!p) return;
  p[3] = 1;
  free(p);
}

void malloc_negative_bug(void) {
  int *p = malloc(4 * sizeof(int));
  if (!p) return;
  p[-1] = 1; // EXPECT: OOB
  free(p);
}

void malloc_negative_safe(void) {
  int *p = malloc(4 * sizeof(int));
  if (!p) return;
  p[0] = 1;
  free(p);
}

int calloc_read_bug(void) {
  int *p = calloc(4, sizeof(int));
  if (!p) return 0;
  int value = p[4]; // EXPECT: OOB
  free(p);
  return value;
}

int calloc_read_safe(void) {
  int *p = calloc(4, sizeof(int));
  if (!p) return 0;
  int value = p[3];
  free(p);
  return value;
}

void heap_offset_bug(void) {
  int *p = malloc(4 * sizeof(int));
  if (!p) return;
  int *q = p + 1;
  q[3] = 1; // EXPECT: OOB
  free(p);
}

void heap_offset_safe(void) {
  int *p = malloc(4 * sizeof(int));
  if (!p) return;
  int *q = p + 1;
  q[2] = 1;
  free(p);
}
