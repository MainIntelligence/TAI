//Arrays of arrays, structs of arrays, and what overlaps
#include <stdio.h>
#define N 3

struct grid { int cells[N][N]; int total; };
union both { int whole; unsigned char parts[4]; };
enum side { LEFT = -1, MIDDLE, RIGHT };

void multiply(int a[N][N], int b[][N], int out[N][N]) {
  for (int i = 0; i < N; i++)
    for (int j = 0; j < N; j++) {
      out[i][j] = 0;
      for (int k = 0; k < N; k++) out[i][j] += a[i][k] * b[k][j];
    }
}

struct grid fill(int from) {
  struct grid g = {.total = 0};
  for (int i = 0; i < N * N; i++) {
    g.cells[i / N][i % N] = from + i;
    g.total += from + i;
  }
  return g;
}

int main(void) {
  int a[N][N] = {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}}, id[N][N] = {{1}, {0, 1}, {0, 0, 1}}, out[N][N];
  multiply(a, a, out);
  for (int i = 0; i < N; i++) printf("%d %d %d\n", out[i][0], out[i][1], out[i][2]);
  multiply(a, id, out);
  printf("%d %zu %zu\n", out[2][1], sizeof a, sizeof a[0]);
  struct grid g = fill(10), h = g;
  h.cells[1][1] = 0;
  printf("%d %d %d %zu\n", g.total, g.cells[1][1], h.cells[1][1], sizeof(struct grid));
  union both u;
  u.whole = 0x01020304;
  printf("%d %d %zu\n", u.parts[0], u.parts[3], sizeof u);
  enum side s = LEFT;
  printf("%d %d %d\n", s, MIDDLE, RIGHT);
  int *p = &a[1][0], n = 0;
  while (n < 3) printf("%d ", *(p + n++));
  printf("\n");
  return 0;
}
