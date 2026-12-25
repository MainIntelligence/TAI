//switch, do, and what falls through
#include <stdio.h>
#include <string.h>

int days(int month, int year) {
  switch (month) {
    case 2: return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0) ? 29 : 28;
    case 4: case 6: case 9: case 11: return 30;
    default: return 31;
  }
}

const char *size(int n) {
  if (n < 10) return "small";
  return n < 100 ? "middling" : "big";
}

int main(void) {
  int all = 0, m = 1;
  do { all += days(m, 2024); m++; } while (m <= 12);
  printf("%d days\n", all);
  const char *names[3] = {"Ann", "Ben", "Cy"};
  for (int i = 0; i < 3; i++) {
    switch (i) {
      case 0: printf("first ");
      case 1: printf("early "); break;
      case 2: printf("last ");
    }
    printf("%s %d\n", names[i], (int)strlen(names[i]));
  }
  for (int n = 5; n < 5000; n *= 10) printf("%s\n", size(n));
  return 0;
}
