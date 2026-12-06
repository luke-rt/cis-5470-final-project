int get_bug(int i) {
  int a[8] = {0};
  return a[i];  // EXPECT: OOB
}

int get_checked_safe(int i) {
  int a[8] = {0};
  if (i < 0 || i >= 8)
    return -1;
  return a[i];
}

int get_half_checked_bug(int i) {
  int a[8] = {0};
  if (i >= 8)
    return -1;
  return a[i];  // EXPECT: OOB
}
