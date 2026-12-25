//Primes below a million, counted: as much work as small programs do
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LIMIT 1000000

int main(void) {
  char *out = calloc(LIMIT, 1);
  int count = 0, last = 0;
  for (int i = 2; i < LIMIT; i++) {
    if (out[i]) continue;
    count++;
    last = i;
    for (long j = (long)i * i; j < LIMIT; j += i) out[j] = 1;
  }
  free(out);
  printf("%d %d\n", count, last);
  int *a = malloc(4 * sizeof(int)), n = 0, room = 4;
  for (int i = 0; i < 100; i++) {
    if (n == room) a = realloc(a, (room *= 2) * sizeof(int));
    a[n++] = (i * 7919) % 101;
  }
  for (int i = 1; i < n; i++) {
    int v = a[i], j = i - 1;
    for (; j >= 0 && a[j] > v; j--) a[j + 1] = a[j];
    a[j + 1] = v;
  }
  printf("%d %d %d %d\n", a[0], a[50], a[99], room);
  free(a);
  return 0;
}
