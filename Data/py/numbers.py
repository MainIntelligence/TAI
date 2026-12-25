# Whole numbers without end, division that goes down, and decimals as they're printed
print(-7 // 2, -7 % 2, 7 // -2, 7 % -2, -7 / 2, 7.5 // 2, -7.5 % 2)
print(2 ** 100, 2 ** -1, 9223372036854775807 + 1, -(10 ** 20) // 7, 10 ** 20 % -7)
print(0.1 + 0.2, 1e16, 1e15, 1.0, 1e-5, 0.0001, 123456789.123, 1 / 3, 1e300 * 1e10)
print(int("-42"), int("ff", 16), int(3.99), float("2.5"), round(2.5), round(3.5), round(2.675, 2), round(1234, -2))
print(5 & 3, 5 | 3, 5 ^ 3, ~5, 1 << 70, -1 >> 3, True + True, bin(10), hex(255), oct(8))


def fact(n):
    return 1 if n < 2 else n * fact(n - 1)


def primes(n):
    sieve = [True] * (n + 1)
    sieve[0:2] = [False, False]
    for i in range(2, int(n ** 0.5) + 1):
        if sieve[i]:
            for j in range(i * i, n + 1, i):
                sieve[j] = False
    return [i for i, p in enumerate(sieve) if p]


def fib():
    a, b = 0, 1
    while True:
        yield a
        a, b = b, a + b


print(fact(30))
print(primes(50), sum(primes(1000)))
f = fib()
print([next(f) for _ in range(15)])
for x in fib():
    if x > 10 ** 25:
        print(x, len(str(x)))
        break
else:
    print("never")
print(1 < 2 < 3, 1 < 3 < 2, 3 > 2 != 1, not 0, 0 or "x", [] and 1, None is None)
print(f"{1234567.891:,.2f} {255:08b} {255:#x} {-5:+d} {3.0:g} {0.000012345:g} {42:^10}|")
print(divmod(-17, 5), abs(-3.5), min(3, 1, 2), max([4, 9, 2], key=lambda x: -x), sum([0.1] * 3))
