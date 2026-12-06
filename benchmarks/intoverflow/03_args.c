int add_bug(int a, int b) {
  return a + b;  // EXPECT: INT_OVERFLOW
}

int add_checked_safe(int a, int b) {
  if (a > 1000 || a < -1000)
    return 0;
  if (b > 1000 || b < -1000)
    return 0;
  return a + b;
}

int add_half_checked_bug(int a, int b) {
  if (a > 1000 || a < -1000)
    return 0;
  if (b > 1000)
    return 0;
  return a + b;  // EXPECT: INT_OVERFLOW
}
