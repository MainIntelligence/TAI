//How many steps from each number down to 1, and the longest way there
#include <stdio.h>

int steps(int n) {
  int count = 0;
  while (n != 1) {
    if (n % 2 == 0) n /= 2;
    else n = 3 * n + 1;
    count++;
  }
  return count;
}

int main(void) {
  int best = 1, most = 0;
  for (int i = 1; i <= 30; i++) {
    int s = steps(i);
    if (s > most) { most = s; best = i; }
  }
  printf("the longest way is from %d: %d steps\n", best, most);
  for (int i = 1; i <= 5; i++) printf("%d ", steps(i));
  printf("\n");
  return 0;
}
