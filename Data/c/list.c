//A list in memory it asks for: made, turned round, summed and given back
#include <stdio.h>
#include <stdlib.h>

typedef struct node {
  int value;
  struct node *next;
} Node;

static int made = 0;

Node *push(Node *head, int value) {
  Node *n = malloc(sizeof *n);
  if (!n) return NULL;
  n->value = value;
  n->next = head;
  made++;
  return n;
}

Node *reverse(Node *head) {
  Node *back = NULL;
  while (head) {
    Node *next = head->next;
    head->next = back;
    back = head;
    head = next;
  }
  return back;
}

int main() {
  Node *list = NULL;
  for (int i = 1; i <= 5; i++) list = push(list, i * i);
  for (Node *n = list; n; n = n->next) printf("%d ", n->value);
  printf("\n");
  list = reverse(list);
  int sum = 0;
  for (Node *n = list; n != NULL; n = n->next) {
    printf("%d%s", n->value, n->next ? " -> " : "\n");
    sum += n->value;
  }
  printf("made %d, sum %d\n", made, sum);
  while (list) {
    Node *next = list->next;
    free(list);
    list = next;
  }
  return 0;
}
