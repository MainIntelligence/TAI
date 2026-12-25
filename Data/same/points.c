//Structs: made, copied, given and kept in a list linked one to the next
#include <stdio.h>
#include <stdlib.h>

struct point { int x, y; };
typedef struct node { int value; struct node *next; } node;

int dot(struct point a, struct point b) { return a.x * b.x + a.y * b.y; }

node *push(node *top, int v) {
  node *n = malloc(sizeof(node));
  n->value = v;
  n->next = top;
  return n;
}

int main(void) {
  struct point p = {3, 4}, q = p;
  q.x = 10;
  printf("%d %d %d\n", p.x, q.x, dot(p, q));
  node *list = NULL;
  for (int i = 0; i < 5; i++) list = push(list, i * i);
  int total = 0;
  while (list) {
    node *gone = list;
    printf("%d ", list->value);
    total += list->value;
    list = list->next;
    free(gone);
  }
  printf("= %d\n", total);
  return 0;
}
