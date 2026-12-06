#include <stdio.h>
#include <stdlib.h>

int select_bug(void) {
  int small[4] = {0}, big[8] = {0};
  int *p = getchar() > 0 ? small : big;
  return p[5]; // EXPECT: OOB
}

int select_safe(void) {
  int small[4] = {0}, big[8] = {0};
  int *p = getchar() > 0 ? small : big;
  return p[3];
}

int branch_heap_bug(void) {
  int stack[16] = {0};
  int *heap = malloc(4 * sizeof(int));
  if (!heap) return 0;
  int *p;
  if (getchar() == 'h')
    p = heap;
  else
    p = stack;
  int v = p[4]; // EXPECT: OOB
  free(heap);
  return v;
}

int branch_heap_safe(void) {
  int stack[16] = {0};
  int *heap = malloc(4 * sizeof(int));
  if (!heap) return 0;
  int *p;
  if (getchar() == 'h')
    p = heap;
  else
    p = stack;
  int v = p[3];
  free(heap);
  return v;
}

int double_pointer_bug(void) {
  int a[4] = {0}, b[6] = {0};
  int *p = a;
  int **pp = &p;
  if (getchar() > 0)
    *pp = b;
  return (*pp)[4]; // EXPECT: OOB
}

int double_pointer_safe(void) {
  int a[4] = {0}, b[6] = {0};
  int *p = a;
  int **pp = &p;
  if (getchar() > 0)
    *pp = b;
  return (*pp)[3];
}
