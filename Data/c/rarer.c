//Rarer forms: a file of its own, what overlaps, kinds with names, static, void *, texts side by side
#include <stdio.h>
#include "rarer.h"
#define EMPTY
#define SQ(x) ((x) * (x))
struct later;
union bits { int n; char c[4]; };
typedef union { int n; float f; } Both;
typedef enum { NO, YES = 3 } Answer;
typedef enum color { RED, GREEN } Color;
typedef int row[3];
typedef unsigned long big;
int twice(int);
static double half(const double x) { return x / 2.0; }
int nothing(void);
struct later { int a; struct later *b; };
const bool yes = true;
void swap(void *p, const void *q) { *(char *)p = *(const char *)q; }
int main(void) {
  Both b = {.n = 1};
  row r = {1, 2, 3};
  Answer a = YES;
  enum color c = GREEN;
  big h = sizeof(row) + sizeof r + sizeof(int *);
  char x = 'x', y = 'y';
  swap(&x, &y);
  struct later z = {1, NULL}, *w = &z;
  w->b = w;
  r[1] += r[2] *= 2;
  printf("%d %d %d %lu %c %d %d\n", b.n, a, c, h, x, SQ(3), w->b->b->a);
  printf("a" "b" "%.2f %d\n", half(twice(7)), yes && !false ? r[1] : -1);
  do { h /= 2; if (h > 3) continue; } while (h);
  { int in = 5; printf("%d\n", in ^ 1 | 8); }
  return nothing();
}
int twice(int n) { return 2 * n; }
int nothing(void) { return 0; }
