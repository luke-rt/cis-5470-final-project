int last_safe(void) {
  int a[10] = {0};
  return a[9];
}

int past_end_bug(void) {
  int a[10] = {0};
  return a[10];  // EXPECT: OOB
}

int negative_bug(void) {
  int a[10] = {0};
  return a[-1];  // EXPECT: OOB
}
