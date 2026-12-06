int pointer_offset_bug(void) {
  int a[5] = {0};
  int *p = a + 1;
  int *q = p;
  return q[4]; // EXPECT: OOB
}

int pointer_offset_safe(void) {
  int a[5] = {0};
  int *p = a + 1;
  int *q = p;
  return q[3];
}
