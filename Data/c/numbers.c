//Sizes, signs and conversions: what C's numbers become when they meet
#include <stdio.h>
#include <limits.h>

int main(void) {
  char c = 200;
  unsigned char u = 200;
  short s = (short)40000;
  unsigned w = 0;
  long big = 3000000000;
  w--;
  printf("%d %d %d %u %ld\n", c, u, s, w, big);
  printf("%d %d %d\n", -1 < 1u, -1L < 1u, -1 < (unsigned char)1);
  printf("%d %d %d %d\n", -7 / 2, -7 % 2, 7 / -2, 7 % -2);
  printf("%.3f %.3f %d\n", 5 / 2.0, (double)(5 / 2), (int)-2.9);
  printf("%d %d\n", INT_MAX, INT_MIN);
  printf("%u %lu\n", UINT_MAX + 1u, ULONG_MAX);
  printf("%d %u %x %o\n", 1 << 10, 0xF0u >> 4, 255, 8);
  printf("%d %d\n", 017, 0x1F);
  printf("%zu %zu %zu %zu %zu\n", sizeof(int), sizeof(long), sizeof(char), sizeof 'a', sizeof(double));
  printf("%d %u\n", ~5, ~5u);
  float f = 0.1f;
  double d = 0.1;
  printf("%d %.10f %.10f\n", f == d, f, d);
  printf("%d %d\n", (char)300, (unsigned char)-1);
  u += 100;
  c = c + 1;
  printf("%d %d\n", u, c);
  bool b = 5;
  printf("%d %d %d\n", b, !!0.5, !3);
  unsigned long h = 5381;
  for (const char *p = "hash me"; *p; p++) h = h * 33 + *p;
  printf("%lu %lx\n", h, h);
  printf("%d %d\n", 'a' + 1, '\n');
  printf("%g %e %G %.0f %5.1f|%-8.2f|%+d|%05d|%-5d|%5s|%-5s|%.2s\n", 1e10, 12345.678, 1e-10, 2.5, 3.14159, 2.0, 7, 42, 42, "ab", "cd", "xyz");
  printf("%c%c%%\n", 'o', 107);
  printf("%lu %d\n", 18446744073709551615u / 3, (int)(18446744073709551615u % 10));
  return 0;
}
