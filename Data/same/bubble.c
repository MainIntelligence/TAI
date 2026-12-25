//A list put in order, with a function given an array
#include <stdio.h>
#define SIZE 8

void sort(int *a, int n) {
  for (int i = 0; i < n - 1; i++) {
    for (int j = 0; j < n - 1 - i; j++) {
      if (a[j] > a[j + 1]) {
        int t = a[j];
        a[j] = a[j + 1];
        a[j + 1] = t;
      }
    }
  }
}

int sum(const int *a, int n) {
  int s = 0;
  for (int i = 0; i < n; i++) s += a[i];
  return s;
}

int main(void) {
  int a[SIZE] = {5, 2, 9, 1, 7, 3, 8, 6};
  sort(a, SIZE);
  for (int i = 0; i < SIZE; i++) printf("%d%s", a[i], i < SIZE - 1 ? ", " : "\n");
  printf("sum %d, average %.3f\n", sum(a, SIZE), (double)sum(a, SIZE) / SIZE);
  printf("%d %d\n", -7 / 2, -7 % 2);
  return 0;
}
