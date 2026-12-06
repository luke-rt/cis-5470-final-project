void fill_safe(void) {
  int a[10];
  for (int i = 0; i < 10; i++)
    a[i] = i;
}

void fill_bug(void) {
  int a[10];
  for (int i = 0; i <= 10; i++)
    a[i] = i;  // EXPECT: OOB
}

void post_loop_index_safe(void) {
  int a[5];
  int i = 0;
  while (i < 4) i++;
  a[i] = 1;
}

void post_loop_index_bug(void) {
  int a[4];
  int i = 0;
  while (i < 4) i++;
  a[i] = 1; // EXPECT: OOB
}

void countdown_index_safe(void) {
  int a[1];
  int i = 4;
  while (i > 0) i--;
  a[i] = 1;
}

void countdown_index_bug(void) {
  int a[1];
  int i = 4;
  while (i >= 0) i--;
  a[i] = 1; // EXPECT: OOB
}
