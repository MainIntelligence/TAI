//Decimals: roots by halving, series, mathematics
#include <stdio.h>
#include <math.h>
#include <float.h>

typedef double real;

real root(real x) {
  real lo = 0, hi = x < 1 ? 1 : x;
  while (hi - lo > DBL_EPSILON * hi) {
    real mid = lo + (hi - lo) / 2;
    if (mid == lo || mid == hi) break;
    if (mid * mid > x) hi = mid; else lo = mid;
  }
  return lo;
}

int main(void) {
  printf("%.12f %.12f\n", root(2), sqrt(2));
  real e = 1, term = 1;
  for (int i = 1; i < 20; i++) { term /= i; e += term; }
  printf("%.15f %d\n", e, fabs(e - M_E) < 1e-12);
  printf("%.6f %.6f %.6f %.6f\n", sin(1), cos(M_PI), atan2(1, -1), pow(2, 0.5));
  printf("%.1f %.1f %.1f %.1f %g\n", floor(-2.5), ceil(-2.5), round(2.5), trunc(-2.7), fmod(7.5, 2));
  float f = 16777216.0f;
  f += 1;
  printf("%.1f %.17g\n", f, 0.1 + 0.2);
  long n = 1e15;
  unsigned long m = 1.8e19;
  printf("%ld %lu %d\n", n, m, (int)(0.7 * 10));
  double zero = 0;
  printf("%d %d %f\n", zero / zero == zero / zero, -zero == 0, 1 / zero);
  if (0.1) printf("so\n");
  return 0;
}
