//switch, do, ?:, what falls through, and what's kept between calls
#include <stdio.h>
#include <stdlib.h>

int next(void) {
  static int n = 10;
  static int step = 1;
  n += step++;
  return n;
}

int n(int k) { return k * 2; }

const char *kind(int c) {
  switch (c) {
    case '0': case '1': case '2': return "digit";
    case ' ':
    case '\t': return "space";
    default: break;
  }
  return c >= 'a' ? c == 'e' ? "vowel e" : "letter" : "other";
}

int main(void) {
  int i = 0, sum = 0;
  do {
    switch (i % 4) {
      case 0: sum += 1;
      case 1: sum += 10; break;
      case 2: if (sum > 50) break; sum += 100;
      default: for (;;) { if (++sum % 2) break; }
    }
    if (i == 9) continue;
    printf("%d:%d ", i, sum);
  } while (++i < 12);
  printf("\n%d ", next());
  printf("%d %d\n", next(), n(3));
  for (const char *s = "1 ez"; *s; ++s) printf("%s, ", kind(*s));
  printf("\n");
  int a, b;
  a = b = 7;
  a += b -= 2;
  printf("%d %d %d\n", a, b, (a > b, a & b));
  if (a) { printf("leaving\n"); exit(0); }
  printf("never\n");
}
