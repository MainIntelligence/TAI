//Decimals, laid out in columns
#include <stdio.h>
#include <math.h>

double warm(double c) { return c * 9 / 5 + 32; }

int main(void) {
  printf("%5s %7s\n", "C", "F");
  for (int c = -20; c <= 40; c += 20) printf("%5d %7.1f\n", c, warm(c));
  double x = 2.0;
  for (int i = 0; i < 6; i++) x = (x + 2 / x) / 2;
  printf("%.10f %s\n", x, fabs(x - sqrt(2)) < 1e-9 ? "close" : "far");
  printf("%.3f %d\n", pow(2, 0.5), (int)floor(-2.5));
  return 0;
}
