//Texts: counted, compared, turned round, joined
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

#define MAX 64
#define MIN(a, b) ((a) < (b) ? (a) : (b))

void turn(char *s) {
  size_t i = 0, j = strlen(s);
  while (i + 1 < j) {
    char t = s[i];
    s[i++] = s[--j];
    s[j] = t;
  }
}

int words(const char *s) {
  int n = 0, in = 0;
  for (; *s; s++) {
    if (isspace(*s)) in = 0;
    else if (!in) { in = 1; n++; }
  }
  return n;
}

int main(void) {
  char buf[MAX] = "the quick brown fox";
  int count[26] = {0};
  printf("%zu %d\n", strlen(buf), words(buf));
  for (char *p = buf; *p; p++) if (isalpha(*p)) count[*p - 'a']++;
  for (int i = 0; i < 26; i++) if (count[i] > 1) printf("%c=%d ", i + 'a', count[i]);
  puts("");
  turn(buf);
  puts(buf);
  strcat(buf, "!");
  printf("%s %d\n", buf, strcmp("abc", "abd") < 0);
  char *copy = malloc(strlen(buf) + 1);
  strcpy(copy, buf);
  for (char *p = copy; (*p = toupper(*p)); p++) ;
  printf("%s\n%s\n", copy, strchr(copy, 'Q'));
  printf("%d %s\n", MIN(3 + 4, 2 * 5), strstr("a needle here", "need"));
  printf("%d\n", atoi("  -42abc") + 1);
  free(copy);
  return 0;
}
