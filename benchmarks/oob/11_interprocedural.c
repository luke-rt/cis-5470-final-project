#include <stdlib.h>

static int index_value(int i) {
  return i;
}

static int read_bad(int *p, int i) {
  return p[i]; // EXPECT: OOB
}

static int read_safe(int *p, int i) {
  return p[i];
}

static int *offset(int *p) {
  return p + 2;
}

static void set_pointer(int **p, int *base) {
  *p = offset(base);
}

static int *allocate(void) {
  return malloc(4 * sizeof(int));
}

int return_index_bug(void) {
  int a[4] = {0};
  return a[index_value(4)]; // EXPECT: OOB
}

int return_index_safe(void) {
  int a[4] = {0};
  return a[index_value(3)];
}

int callee_access_bug(void) {
  int a[4] = {0};
  return read_bad(a + 1, 3);
}

int callee_access_safe(void) {
  int a[4] = {0};
  return read_safe(a + 1, 2);
}

int pointer_return_bug(void) {
  int a[4] = {0};
  int *p = offset(a);
  return p[2]; // EXPECT: OOB
}

int pointer_return_safe(void) {
  int a[4] = {0};
  int *p = offset(a);
  return p[1];
}

int pointer_store_bug(void) {
  int a[4] = {0};
  int *p = a;
  set_pointer(&p, a);
  return p[2]; // EXPECT: OOB
}

int pointer_store_safe(void) {
  int a[4] = {0};
  int *p = a;
  set_pointer(&p, a);
  return p[1];
}

int heap_return_bug(void) {
  int *p = allocate();
  int value = p[4]; // EXPECT: OOB
  free(p);
  return value;
}

int heap_return_safe(void) {
  int *p = allocate();
  int value = p[3];
  free(p);
  return value;
}
