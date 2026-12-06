#include <stdlib.h>

struct Packet {
  int len;
  char data[8];
  int checksum;
};

struct Point {
  int x;
  int y;
};

int field_array_bug(int i) {
  struct Packet pkt = {0};
  if (i < 0 || i > 8) return 0;
  return pkt.data[i]; // EXPECT: OOB
}

int field_array_safe(int i) {
  struct Packet pkt = {0};
  if (i < 0 || i >= 8) return 0;
  return pkt.data[i];
}

int matrix_bug(void) {
  int m[3][4] = {0};
  return m[1][4]; // EXPECT: OOB
}

int matrix_safe(void) {
  int m[3][4] = {0};
  return m[2][3];
}

void struct_array_bug(void) {
  struct Point pts[4];
  for (int i = 0; i <= 4; i++)
    pts[i].y = i; // EXPECT: OOB
}

void struct_array_safe(void) {
  struct Point pts[4];
  for (int i = 0; i < 4; i++)
    pts[i].y = i;
}

int heap_struct_bug(void) {
  struct Point *pts = malloc(3 * sizeof(struct Point));
  if (!pts) return 0;
  struct Point *q = pts + 2;
  int v = q[1].x; // EXPECT: OOB
  free(pts);
  return v;
}

int heap_struct_safe(void) {
  struct Point *pts = malloc(3 * sizeof(struct Point));
  if (!pts) return 0;
  struct Point *q = pts + 2;
  int v = q[0].y;
  free(pts);
  return v;
}

int struct_alias_bug(void) {
  struct Point pt = {0};
  int *p = &pt.x;
  return p[2]; // EXPECT: OOB
}

int struct_alias_safe(void) {
  struct Point pt = {0};
  int *p = &pt.x;
  return p[1];
}
