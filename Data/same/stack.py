# A list that grows and shrinks, and one made from another
def evens(xs):
    n = 0
    for x in xs:
        if x % 2 == 0:
            n += 1
    return n


xs = []
for i in range(6):
    xs.append(i * i)
print(len(xs), xs[0], xs[5])
last = xs[len(xs) - 1]
xs.pop()
print(last, len(xs), evens(xs))
squares = [x * 2 for x in xs if x > 1]
biggest = squares[0]
for s in squares:
    if s > biggest:
        biggest = s
print("biggest", biggest, "of", len(squares))
