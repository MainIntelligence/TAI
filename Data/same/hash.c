//Numbers that go round at their size: a hash, and random numbers that aren't
#include <stdio.h>

unsigned int hash(const char *s) {
  unsigned int h = 2166136261u;
  for (int i = 0; s[i] != '\0'; i++) {
    h ^= (unsigned char)s[i];
    h *= 16777619u;
  }
  return h;
}

static unsigned int seed = 42;

int roll(int n) {
  seed = seed * 1103515245u + 12345u;
  return (int)((seed / 65536u) % (unsigned int)n);
}

int main(void) {
  printf("%u %u %u\n", hash("a"), hash("hello"), hash(""));
  for (int i = 0; i < 10; i++) printf("%d ", roll(6) + 1);
  printf("\n%x\n", hash("hex") >> 4);
  return 0;
}
