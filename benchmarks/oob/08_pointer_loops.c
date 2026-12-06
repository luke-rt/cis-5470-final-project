#include <stdlib.h>

void stack_walk_bug(void) {
  int a[10];
  for (int *p = a; p <= a + 10; p++)
    *p = 0; // EXPECT: OOB
}

void stack_walk_safe(void) {
  int a[10];
  for (int *p = a; p < a + 10; p++)
    *p = 0;
}

void heap_walk_bug(void) {
  int *buf = malloc(8 * sizeof(int));
  if (!buf) return;
  int *end = buf + 8;
  for (int *p = buf; p <= end; p++)
    *p = 0; // EXPECT: OOB
  free(buf);
}

void heap_walk_safe(void) {
  int *buf = malloc(8 * sizeof(int));
  if (!buf) return;
  int *end = buf + 8;
  for (int *p = buf; p < end; p++)
    *p = 0;
  free(buf);
}

void heap_index_alias_bug(void) {
  int *buf = malloc(8 * sizeof(int));
  if (!buf) return;
  int *q = buf;
  for (int i = 0; i <= 8; i++)
    q[i] = i; // EXPECT: OOB
  free(buf);
}

void heap_index_alias_safe(void) {
  int *buf = malloc(8 * sizeof(int));
  if (!buf) return;
  int *q = buf;
  for (int i = 0; i < 8; i++)
    q[i] = i;
  free(buf);
}

void heap_unsigned_bug(void) {
  long *buf = malloc(4 * sizeof(long));
  if (!buf) return;
  for (unsigned i = 0; i <= 4; i++)
    buf[i] = 0; // EXPECT: OOB
  free(buf);
}

void heap_unsigned_safe(void) {
  long *buf = malloc(4 * sizeof(long));
  if (!buf) return;
  for (unsigned i = 0; i < 4; i++)
    buf[i] = 0;
  free(buf);
}

void byte_walk_bug(void) {
  int a[4];
  char *end = (char *)(a + 4);
  for (char *p = (char *)a; p <= end; p++)
    *p = 0; // EXPECT: OOB
}

void byte_walk_safe(void) {
  int a[4];
  char *end = (char *)(a + 4);
  for (char *p = (char *)a; p < end; p++)
    *p = 0;
}

void stride_two_bug(void) {
  int a[9];
  for (int *p = a; p < a + 9; p += 2)
    p[1] = 0; // EXPECT: OOB
}

void stride_two_safe(void) {
  int a[10];
  for (int *p = a; p < a + 10; p += 2)
    p[1] = 0;
}

int unsigned_check_bug(int i) {
  int a[10] = {0};
  if ((unsigned)i <= 10)
    return a[i]; // EXPECT: OOB
  return 0;
}

int unsigned_check_safe(int i) {
  int a[10] = {0};
  if ((unsigned)i < 10)
    return a[i];
  return 0;
}
