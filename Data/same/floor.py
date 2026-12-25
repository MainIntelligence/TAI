# Division and remainders below zero go down in Python
def clock(hour, more):
    return (hour + more) % 24


print(-7 // 2, -7 % 2, 7 // 2, 7 % 2)
print(clock(22, 5), clock(3, -10))
for n in range(-3, 4):
    print(n, n // 2, n % 3)
a, b = 3, 10
a, b = b, a
print(a, b, a / b, a / 5)
